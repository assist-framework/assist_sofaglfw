cmake_minimum_required(VERSION 3.5)
project(assist_sofaglfw)

# macro(sofa_create_package_with_targets)
# endmacro()

set(SOFAGLFW_USEX11 OFF CACHE BOOL "" FORCE)
#Add real sofapython 3 module (change callback to let libraries where they should in the lib directoory)
add_sofa_plugin(simpleini)
add_sofa_plugin(SofaGLFW/SofaGLFW)
add_sofa_plugin(SofaGLFW/SofaImGui)
add_sofa_plugin(SofaGLFW/exe)

target_compile_definitions(SofaGLFW PRIVATE SOFAGLFW_USEX11_INTERNAL=OFF)
# target_compile_definitions(SofaGLFW PRIVATE GLFW_BUILD_WAYLAND=ON)


# add_sofa_plugin(SofaGLFW/SofaImGui)
# add_sofa_python(SofaGLFW/exe)

# set(CMAKE_CXX_STANDARD 17)
# add_compile_options(-Wall -Wextra -Wpedantic -Wno-deprecated -Wno-deprecated-declarations)
#
# set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
#
# include_directories(src/)
#
# file(GLOB_RECURSE HEADER_FILES
#     "src/*.h"
#     "src/*.inl"
# )
#
# file(GLOB_RECURSE SOURCE_FILES
#     "src/*.cpp"
# )
#
# find_package(assist_sofa REQUIRED)
#
# find_package(SofaPython3::Plugin REQUIRED)
#
# add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
# target_link_libraries(${PROJECT_NAME}
#     assist_pylib
#     assist_sofa
#     SofaPython3::Plugin
# )
#
# assist_create_autoload(${PROJECT_NAME}
#     assist_pylib
#     assist_sofa
# )
#
# ##Copy Sofapython dir to install
# add_custom_target(copy_python3 ALL
#     COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/lib/python3 ${ASSIST_INSTALL_LIBS}/python3
# )
