cmake_minimum_required(VERSION 3.16)
project(CAN_decoder CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(decoder
    src/main.cpp
    src/decoder.cpp
)

target_include_directories(decoder PRIVATE src)
target_compile_options(decoder PRIVATE -Wall -Wextra)
