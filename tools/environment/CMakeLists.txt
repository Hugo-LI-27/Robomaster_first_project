cmake_minimum_required(VERSION 3.22)
project(RoboMasterEnvironmentCheck LANGUAGES C CXX)

# Standalone diagnostic retained from setup. The normal workflow uses the project root.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Resolve the already installed library. No download or package installation.
find_package(raylib CONFIG REQUIRED)

add_executable(cpp_environment_check cpp_check.cpp)
add_executable(raylib_environment_check raylib_check.cpp)
target_link_libraries(raylib_environment_check PRIVATE raylib)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(cpp_environment_check PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(raylib_environment_check PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME cpp_runtime COMMAND cpp_environment_check)
add_test(NAME raylib_3d_render COMMAND raylib_environment_check --smoke)
set_tests_properties(cpp_runtime raylib_3d_render PROPERTIES TIMEOUT 20)

# Keep DLL lookup consistent even if ctest is launched outside the preset.
if(WIN32)
    get_filename_component(toolchain_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set_tests_properties(cpp_runtime raylib_3d_render PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${toolchain_bin}")
endif()
