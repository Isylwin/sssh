cmake_minimum_required(VERSION 3.13)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(sssh)

file(GLOB_RECURSE SOURCE_FILES src/*.cpp src/*.hpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard

include_directories(inc)

add_executable(sssh ${SOURCE_FILES})
target_link_libraries(sssh PRIVATE readline)
