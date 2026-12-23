cmake_minimum_required(VERSION 3.22)
project(RoboMasterSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ROBOMASTER_WITH_RAYLIB "Build the Raylib environment check" ON)

# Environment checks only. Gameplay code will be added after the learning plan is agreed.
add_executable(cpp_environment_check tools/environment/console_check.cpp)
target_compile_options(cpp_environment_check PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME cpp_environment COMMAND cpp_environment_check)
    set_tests_properties(cpp_environment PROPERTIES TIMEOUT 20)
endif()

if(ROBOMASTER_WITH_RAYLIB)
    find_package(raylib CONFIG REQUIRED)
    add_executable(raylib_environment_check tools/environment/raylib_check.cpp)
    target_link_libraries(raylib_environment_check PRIVATE raylib)
    target_compile_options(raylib_environment_check PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)
    if(BUILD_TESTING)
        add_test(NAME raylib_3d_render COMMAND raylib_environment_check --smoke)
        set_tests_properties(raylib_3d_render PROPERTIES TIMEOUT 20)
    endif()
endif()

# ctest also works when launched directly, without inheriting a preset's PATH.
if(WIN32 AND BUILD_TESTING)
    get_filename_component(toolchain_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set_tests_properties(cpp_environment PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${toolchain_bin}")
    if(ROBOMASTER_WITH_RAYLIB)
        set_tests_properties(raylib_3d_render PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${toolchain_bin}")
    endif()
endif()
