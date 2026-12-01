cmake_minimum_required(VERSION 4.2)
project(P1 C)

set(CMAKE_C_STANDARD 17)

execute_process(
    COMMAND git rev-parse --short HEAD
    OUTPUT_VARIABLE GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE)

add_subdirectory(src)

