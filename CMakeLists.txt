cmake_minimum_required(VERSION 3.16)
project(xmlhtml_parser C)
set(CMAKE_C_STANDARD 99)

add_executable(xmlhtml_parser
    src/main.c
    src/parser.c
)

target_include_directories(xmlhtml_parser PRIVATE src)
