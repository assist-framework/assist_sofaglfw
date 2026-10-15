cmake_minimum_required(VERSION 3.10)
project(assist_sofaglfw)

set(CMAKE_CXX_STANDARD 17)

# This wrapper embeds several upstream projects but also injects ASSIST-owned
# sources into SofaGLFW/SofaImGui.  Never disable warnings directory-wide:
# doing so would hide diagnostics in GlfwGuard.cpp, AssistSofaImGuiExtension.cpp
# and the native assist_sofaglfw targets.
#
# Instead, silence only the source files that already belong to an upstream
# target at the time this helper is called.  Never copy an upstream target's
# include-directory properties: some contain list-valued generator expressions
# whose grouping is lost when they are read back and re-injected.
# ASSIST sources injected afterwards retain the normal project warning policy.
function(_assist_sofaglfw_mark_external_target TARGET_NAME)
    if(NOT TARGET ${TARGET_NAME})
        return()
    endif()

    get_target_property(_assist_external_alias ${TARGET_NAME} ALIASED_TARGET)
    if(_assist_external_alias)
        set(_assist_external_target "${_assist_external_alias}")
    else()
        set(_assist_external_target "${TARGET_NAME}")
    endif()

    get_target_property(_assist_external_type ${_assist_external_target} TYPE)

    # Do not read and re-inject INCLUDE_DIRECTORIES or
    # INTERFACE_INCLUDE_DIRECTORIES here.  Upstream targets can legitimately
    # store several paths inside a single generator expression such as
    # $<BUILD_INTERFACE:path1;path2>.  CMake list expansion loses that grouping
    # when the property is copied and can turn it into invalid relative paths.
    #
    # Header-only targets have no upstream translation units to silence.
    if(_assist_external_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    # TARGET_DIRECTORY source properties are available since CMake 3.18.
    # On older CMake, keep warnings enabled rather than falling back to a
    # target-wide -w that would also hide diagnostics in later ASSIST sources.
    if(CMAKE_VERSION VERSION_LESS "3.18")
        message(STATUS
            "ASSIST SofaGLFW: CMake < 3.18; keeping warnings enabled for external target ${TARGET_NAME}")
        return()
    endif()

    get_target_property(_assist_external_source_dir
        ${_assist_external_target} SOURCE_DIR)
    get_target_property(_assist_external_sources
        ${_assist_external_target} SOURCES)

    foreach(_assist_external_source IN LISTS _assist_external_sources)
        if(_assist_external_source MATCHES "^\\$<")
            continue()
        endif()

        if(IS_ABSOLUTE "${_assist_external_source}")
            set(_assist_external_source_abs "${_assist_external_source}")
        else()
            get_filename_component(_assist_external_source_abs
                "${_assist_external_source}" ABSOLUTE
                BASE_DIR "${_assist_external_source_dir}")
        endif()

        set_property(SOURCE "${_assist_external_source_abs}"
            TARGET_DIRECTORY ${_assist_external_target}
            APPEND PROPERTY COMPILE_OPTIONS
            "$<$<COMPILE_LANG_AND_ID:C,GNU,Clang,AppleClang>:-w>"
            "$<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-w>"
            "$<$<COMPILE_LANG_AND_ID:C,MSVC>:/w>"
            "$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/w>")
    endforeach()
endfunction()

# SofaGLFW uses sofa_find_package(FFMPEG_exec), whose FindFFMPEG_exec.cmake
# lives in the embedded SOFA source tree. CMAKE_MODULE_PATH changes made while
# configuring the sibling assist_sofa directory do not propagate back to this
# sibling directory, so expose that upstream module locally instead of making
# CMake look for a non-existent FFMPEG_execConfig.cmake package.
set(_assist_sofaglfw_sofa_modules
    "${CMAKE_CURRENT_SOURCE_DIR}/../assist_sofa/sofa/cmake/Modules")
if(IS_DIRECTORY "${_assist_sofaglfw_sofa_modules}")
    list(PREPEND CMAKE_MODULE_PATH "${_assist_sofaglfw_sofa_modules}")
endif()
unset(_assist_sofaglfw_sofa_modules)

# SofaImGui calls this hook, but its sources are provided by Git submodules.
# Keep the hook empty so configuring this plugin never downloads code.
macro(sofa_fetch_dependency)
endmacro()

add_subdirectory(simpleini)
_assist_sofaglfw_mark_external_target(SimpleIni)

add_subdirectory(nativefiledialog-extended)
# NFD is a static library linked into the shared SofaImGui library. Its
# GTK/Wayland objects must be compiled with -fPIC (independently of global
# CMAKE_POSITION_INDEPENDENT_CODE and without patching upstream NFD).
set_target_properties(nfd PROPERTIES POSITION_INDEPENDENT_CODE ON)
_assist_sofaglfw_mark_external_target(nfd)

set(imgui_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imgui-docking")
set(ImPlot_SOURCE_DIR "${implot_SOURCE_DIR}/implot")
set(IconFontCppHeaders_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/IconFontCppHeaders)
set(imoguizmo_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imoguizmo")
if(NOT EXISTS "${imgui_SOURCE_DIR}/imgui.cpp" OR NOT EXISTS "${imoguizmo_SOURCE_DIR}/imoguizmo/imoguizmo.hpp")
    message(FATAL_ERROR "Initialize the imgui-docking and imoguizmo Git submodules before building assist_sofaglfw")
endif()

# Keep SofaGLFW/SofaImGui entirely upstream. The only additions are sources
# owned by this plugin and injected at build time; no upstream file is patched.
add_subdirectory(SofaGLFW/SofaGLFW)
_assist_sofaglfw_mark_external_target(SofaGLFW)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM=3)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM_X11=3)
target_compile_definitions(SofaGLFW PRIVATE glfwTerminate=assist_sofaglfw_glfw_terminate)
target_sources(SofaGLFW PRIVATE src/GlfwGuard.cpp)

add_subdirectory(SofaGLFW/SofaImGui)
_assist_sofaglfw_mark_external_target(SofaImGui)

# This tiny extension is compiled *inside* SofaImGui so it uses exactly the
# Dear ImGui ABI/version selected by upstream SofaImGui. It registers an
# AdditionalGUI named "ASSIST" through SofaImGui's public extension API.
target_sources(SofaImGui PRIVATE upstream/AssistSofaImGuiExtension.cpp)

if(UNIX AND NOT APPLE)
    target_link_options(SofaImGui PRIVATE
        "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/SofaImGui.map"
        "LINKER:-Bsymbolic")
endif()

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)
list(REMOVE_ITEM SOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/SofaViewer.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/GlfwGuard.cpp")

find_package(assist_sofa REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_glfw REQUIRED)
find_package(assist_imgui_gl REQUIRED)
find_package(assist_sofa_gl REQUIRED)

# ABI boundary: code that directly instantiates upstream SofaImGui lives here,
# separately from ASSIST's own ImGui-facing plugin target.
add_library(assist_sofaglfw_upstream SHARED src/SofaViewer.cpp)
target_include_directories(assist_sofaglfw_upstream PUBLIC src/)
target_link_libraries(assist_sofaglfw_upstream PRIVATE assist_sofa SofaImGui assist_glfw)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
    assist_imgui_gl
    assist_sofa_gl
    assist_sofaglfw_upstream
)

assist_create_plugin(${PROJECT_NAME}
    auto-load [[
assist_sofa
assist_imgui
assist_glfw
assist_imgui_gl
assist_sofa_gl
]])

# Small standalone entry point. It intentionally reuses assist_main instead of
# duplicating ASSIST initialization/argument parsing. This keeps every current
# and future AST loader (.scn/.flow/.ts/.cm/...) on the exact normal code path.
add_executable(assist_runSofa standalone/assist_sofa.cpp)
set_target_properties(assist_runSofa PROPERTIES OUTPUT_NAME assist_sofa)
# Same default demo as upstream runSofaGLFW, resolved independently of cwd.
# The launcher still sends every scene through ASSIST's AST registry.
target_compile_definitions(assist_runSofa PRIVATE
    "ASSIST_SOFA_CADUCEUS_SOURCE=\"${CMAKE_CURRENT_SOURCE_DIR}/../assist_sofa/sofa/examples/Demos/caduceus.scn\"")

include(GNUInstallDirs)
install(TARGETS assist_runSofa RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
