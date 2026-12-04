cmake_minimum_required(VERSION 3.17)
project(MoonCreesta)

set(CMAKE_CXX_STANDARD 14)

add_executable(MoonCreesta main.cpp)
target_link_libraries(MoonCreesta PRIVATE winmm)
