cmake_minimum_required(VERSION 3.14)
project(lab05 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

option(BUILD_TESTS "Build unit tests with GTest" OFF)

add_subdirectory(banking)

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
