# Builds against the packaged WompLib, to catch a release that can't be linked
cmake_minimum_required(VERSION 3.31)
project(PackageTest LANGUAGES C CXX)

find_package(WompLib REQUIRED)

add_executable(PackageTest main.cpp)
target_link_libraries(PackageTest PRIVATE WompLib::WompLib)
