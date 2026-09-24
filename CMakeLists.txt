cmake_minimum_required(VERSION 3.10)
project(assist_sofaglfw)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wno-deprecated -Wno-deprecated-declarations)

macro(sofa_fetch_dependency)
endmacro()

add_subdirectory(simpleini)
add_subdirectory(nativefiledialog-extended)

include(FetchContent)
FetchContent_Declare(assist_sofaglfw_imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG 11b3a7c8ca23201294464c7f368614a9106af2a1)
FetchContent_GetProperties(assist_sofaglfw_imgui)
if(NOT assist_sofaglfw_imgui_POPULATED)
    FetchContent_Populate(assist_sofaglfw_imgui)
endif()
set(imgui_SOURCE_DIR "${assist_sofaglfw_imgui_SOURCE_DIR}")
set(ImPlot_SOURCE_DIR "${implot_SOURCE_DIR}/implot")
set(IconFontCppHeaders_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/IconFontCppHeaders)

FetchContent_Declare(assist_sofaglfw_imoguizmo
    GIT_REPOSITORY https://github.com/sofa-framework/imoguizmo.git
    GIT_TAG cde9bcff1db79cb365b6ca2576d985d70658b473)
FetchContent_GetProperties(assist_sofaglfw_imoguizmo)
if(NOT assist_sofaglfw_imoguizmo_POPULATED)
    FetchContent_Populate(assist_sofaglfw_imoguizmo)
endif()
set(imoguizmo_SOURCE_DIR "${assist_sofaglfw_imoguizmo_SOURCE_DIR}")

add_sofa_plugin(SofaGLFW/SofaGLFW)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM=3)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM_X11=3)
target_compile_definitions(SofaGLFW PRIVATE glfwTerminate=assist_sofaglfw_glfw_terminate)
target_sources(SofaGLFW PRIVATE src/GlfwGuard.cpp)

add_sofa_plugin(SofaGLFW/SofaImGui)
if(UNIX AND NOT APPLE)
    target_link_options(SofaImGui PRIVATE
        "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/SofaImGui.map"
        "LINKER:-Bsymbolic")
endif()

#add_sofa_plugin(SofaGLFW/exe)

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


add_library(assist_sofaglfw_upstream SHARED src/SofaViewer.cpp)
target_include_directories(assist_sofaglfw_upstream PUBLIC src/)
target_link_libraries(assist_sofaglfw_upstream PRIVATE assist_sofa SofaImGui)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
    assist_sofaglfw_upstream
)

assist_create_autoload(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
)

if(BUILD_TESTING)
    add_executable(assist_sofaglfw_smoke tests/SofaViewerSmoke.cpp)
    target_link_libraries(assist_sofaglfw_smoke PRIVATE assist_sofaglfw_upstream assist_sofa assist_imgui assist_glfw)
endif()
