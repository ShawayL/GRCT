cmake_minimum_required(VERSION 3.14)
project(GRCT VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build tests" ON)

add_library(grct STATIC
    src/grid_connectivity.cpp
)

target_include_directories(grct
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

if(MSVC)
    target_compile_options(grct PRIVATE /utf-8)
endif()

if(BUILD_TESTING)
    enable_testing()

    # Keep CRT settings consistent for gtest on Windows.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    add_subdirectory(third_party/googletest)
    add_subdirectory(tests)
endif()
