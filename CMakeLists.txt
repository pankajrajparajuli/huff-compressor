
cmake_minimum_required(VERSION 3.20)

project(huff_compressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(compressor
    src/main.cpp
    src/huffman.cpp
    src/bit_writer.cpp
)

target_include_directories(compressor PRIVATE include)