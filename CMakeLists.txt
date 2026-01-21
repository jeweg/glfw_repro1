cmake_minimum_required(VERSION 3.20)
project(glfw_transparency_bug_repro)

set(CMAKE_CXX_STANDARD 17)

# Path to GLFW source tree - adjust this to your local clone
set(GLFW_SOURCE_DIR "" CACHE PATH "Path to GLFW source directory")
if(NOT GLFW_SOURCE_DIR OR NOT EXISTS "${GLFW_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR 
        "GLFW_SOURCE_DIR must be set to a valid GLFW source directory.\n"
        "Set it via: cmake -DGLFW_SOURCE_DIR=/path/to/glfw ..\n"
        "Current value: '${GLFW_SOURCE_DIR}'")
endif()
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("${GLFW_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/glfw")

add_compile_definitions(UNICODE _UNICODE)

add_executable(glfw_test_simple main_glfw.cpp)
target_link_libraries(glfw_test_simple glfw)

add_executable(glfw_test_dcomp main_glfw.cpp dcomp_overlay.h)
target_compile_definitions(glfw_test_dcomp PRIVATE USE_DIRECT_COMPOSITION_OVERLAY)
target_link_libraries(glfw_test_dcomp glfw)

add_executable(win32_test_simple main_win32.cpp)
target_link_libraries(win32_test_simple dwmapi)

add_executable(win32_test_dcomp main_win32.cpp dcomp_overlay.h)
target_compile_definitions(win32_test_dcomp PRIVATE USE_DIRECT_COMPOSITION_OVERLAY)
target_link_libraries(win32_test_dcomp dwmapi)