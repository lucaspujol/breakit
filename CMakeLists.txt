cmake_minimum_required(VERSION 3.16)

project(breakit
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(breakit
    src/main.cpp
)

target_compile_options(breakit PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

add_library(clap INTERFACE)
target_include_directories(clap SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

target_link_libraries(breakit PRIVATE clap)