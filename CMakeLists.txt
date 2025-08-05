cmake_minimum_required(VERSION 3.10)
project(cronscheduler CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 用户只需包含 cronscheduler/include 目录
include_directories(include)

add_executable(example example/main.cpp)