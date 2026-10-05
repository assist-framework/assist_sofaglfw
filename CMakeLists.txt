cmake_minimum_required(VERSION 3.10)
project(assist_sofaglfw)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wno-deprecated -Wno-deprecated-declarations)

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
add_subdirectory(nativefiledialog-extended)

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
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM=3)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM_X11=3)
target_compile_definitions(SofaGLFW PRIVATE glfwTerminate=assist_sofaglfw_glfw_terminate)
target_sources(SofaGLFW PRIVATE src/GlfwGuard.cpp)

add_subdirectory(SofaGLFW/SofaImGui)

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
target_link_libraries(assist_sofaglfw_upstream PRIVATE assist_sofa SofaImGui)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
assist_create_plugin(${PROJECT_NAME})
target_link_libraries(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
    assist_imgui_gl
    assist_sofa_gl
    assist_sofaglfw_upstream
)

assist_create_autoload(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
    assist_imgui_gl
    assist_sofa_gl
)

# Small standalone entry point. It intentionally reuses assist_main instead of
# duplicating ASSIST initialization/argument parsing. This keeps every current
# and future AST loader (.scn/.flow/.ts/.cm/...) on the exact normal code path.
add_executable(assist_runSofa standalone/assist_sofa.cpp)
set_target_properties(assist_runSofa PROPERTIES OUTPUT_NAME assist_sofa)

include(GNUInstallDirs)
install(TARGETS assist_runSofa RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
