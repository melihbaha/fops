cmake_minimum_required(VERSION 3.25)
project(melih-tools VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(melih-tools main.c)
target_compile_definitions(melih-tools PRIVATE
        _POSIX_C_SOURCE=200809L
        "APP_NAME=\"${PROJECT_NAME}\""
        "APP_VERSION=\"${PROJECT_VERSION}\""
)
target_compile_options(melih-tools PRIVATE -Wall -Wextra -Wpedantic -Werror -Wvla)