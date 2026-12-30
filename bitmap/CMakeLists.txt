cmake_minimum_required(VERSION 3.31.6)
project(bitmap)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(bitmap src/main.cpp
    src/Bitmap.cpp)
target_include_directories(bitmap PRIVATE include)