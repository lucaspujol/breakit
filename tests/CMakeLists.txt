include(FetchContent)

FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(breakit_tests
    config/test_load.cpp
    config/test_sources.cpp
)

target_include_directories(breakit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(breakit_tests PRIVATE ${BREAKIT_WARNINGS})
target_link_libraries(breakit_tests PRIVATE breakit_core cord Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(breakit_tests)
