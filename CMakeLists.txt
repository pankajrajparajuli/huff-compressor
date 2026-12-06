cmake_minimum_required(VERSION 3.16)
project(huff VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(huff_core STATIC
    src/bit_reader.cpp
    src/bit_writer.cpp
    src/huffman.cpp
    src/codec.cpp
)

target_include_directories(huff_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(huff src/main.cpp)
target_link_libraries(huff PRIVATE huff_core)

install(TARGETS huff
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

enable_testing()
add_executable(test_huff tests/test_huff.cpp)
target_link_libraries(test_huff PRIVATE huff_core)
add_test(NAME HuffTests COMMAND test_huff)