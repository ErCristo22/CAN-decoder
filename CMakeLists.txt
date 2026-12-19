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

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(decoder_tests tests/test_decoder.cpp)
target_link_libraries(decoder_tests PRIVATE decoder_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(decoder_tests)

add_library(decoder_lib src/decoder.cpp)
target_include_directories(decoder_lib PUBLIC src)