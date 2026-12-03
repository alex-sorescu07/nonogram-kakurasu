cmake_minimum_required(VERSION 3.16)
project(nonogram_kakurasu)
set(CMAKE_CXX_STANDARD 20)
add_executable(nonogram_kakurasu
        src/main.cpp
        src/kakurasu.cpp
        src/kakurasu.h
        src/nonogram.cpp
        src/nonogram.h)