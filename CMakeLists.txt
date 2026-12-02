cmake_minimum_required(VERSION 3.25)
project(fops VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(fops main.c)
target_compile_definitions(fops PRIVATE
        _POSIX_C_SOURCE=200809L
        "APP_NAME=\"${PROJECT_NAME}\""
        "APP_VERSION=\"${PROJECT_VERSION}\""
)
target_compile_options(fops PRIVATE -Wall -Wextra -Wpedantic -Werror -Wvla)

include(GNUInstallDirs)
install(TARGETS fops RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})