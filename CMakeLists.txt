cmake_minimum_required(VERSION 3.16)

project(breakit
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BREAKIT_BUILD_TESTS "Build the unit tests (fetches Catch2)" ON)

set(BREAKIT_WARNINGS
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

# Vendored single headers
add_library(clap INTERFACE)
target_include_directories(clap SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

add_library(cord INTERFACE)
target_include_directories(cord SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

# Everything but main, so the tests link the same code
add_library(breakit_core STATIC
    src/config/config.cpp
    src/config/sources.cpp
)
target_include_directories(breakit_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(breakit_core PRIVATE ${BREAKIT_WARNINGS})
target_link_libraries(breakit_core PRIVATE cord)

add_executable(breakit
    src/main.cpp
)
target_compile_options(breakit PRIVATE ${BREAKIT_WARNINGS})
target_link_libraries(breakit PRIVATE breakit_core clap)

if(BREAKIT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
