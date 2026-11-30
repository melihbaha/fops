cmake_minimum_required(VERSION 4.3)
project(melih-tools LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(melih-tools main.c)
target_compile_definitions(melih-tools PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(melih-tools PRIVATE -Wall -Wextra -Wpedantic -Werror -Wvla)