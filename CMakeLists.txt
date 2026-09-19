cmake_minimum_required(VERSION 3.10)
project(assist_sofaglfw)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic -Wno-deprecated -Wno-deprecated-declarations)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)

macro(sofa_fetch_dependency)
endmacro()

add_subdirectory(simpleini)
add_subdirectory(nativefiledialog-extended)

find_package(imgui)


# add_subdirectory(assist_imgui_docking)
# set(imgui_SOURCE_DIR "${imgui_SOURCE_DIR}/imgui")

set(imgui_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imgui-docking")

set(ImPlot_SOURCE_DIR "${implot_SOURCE_DIR}/implot")
set(IconFontCppHeaders_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/IconFontCppHeaders)

add_sofa_plugin(SofaGLFW/SofaGLFW)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM=3)
target_compile_definitions(SofaGLFW PRIVATE GLFW_PLATFORM_X11=3)

# add_sofa_plugin(SofaGLFW/SofaImGui)
# target_link_libraries(SofaImGui PRIVATE assist_imgui_docking)

#add_sofa_plugin(SofaGLFW/exe)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_sofa REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_glfw REQUIRED)


add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
    SofaImGui
)

assist_create_autoload(${PROJECT_NAME}
    assist_sofa
    assist_imgui
    assist_glfw
)

