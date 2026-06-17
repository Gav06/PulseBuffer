cmake_minimum_required(VERSION 3.28)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

project(PulseBuffer)

add_executable(PulseBuffer
    src/main.cpp
    src/wav.cpp
    src/wav.h
)

target_compile_features(PulseBuffer PUBLIC cxx_std_23)
