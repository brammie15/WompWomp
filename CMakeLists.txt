cmake_minimum_required(VERSION 3.31)
project(WompLib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

# Only add the library itself
add_subdirectory(WompLib)

# Optional: allow building tests/examples if a flag is set
option(BUILD_TESTBED "Build the TestBed executable" ON)
if(BUILD_TESTBED)
    add_subdirectory(TestBed)
endif()
