cmake_minimum_required(VERSION 4.2)
project(P1 C)

set(CMAKE_C_STANDARD 17)

execute_process(
    COMMAND git rev-parse --short HEAD
    OUTPUT_VARIABLE GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE)

add_subdirectory(src)

add_custom_target(
    p1-test
    COMMAND p1 --test
    DEPENDS p1
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM
    USES_TERMINAL
)

