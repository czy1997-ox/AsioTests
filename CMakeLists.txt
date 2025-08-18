cmake_minimum_required(VERSION 3.12)
set (CMAKE_C_COMPILER "/opt/gcc10.2/bin/gcc")
set (CMAKE_CXX_COMPILER "/opt/gcc10.2/bin/g++")
project(AsioTests CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 统一可执行文件输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(src/AsioDemos/TimerDemos)
add_subdirectory(src/AsioDemos/NetworkDemos)