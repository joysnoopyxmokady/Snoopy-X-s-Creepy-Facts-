cmake_minimum_required(VERSION 3.15)
project(ludo_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ludo_core
    src/types.cpp
    src/dice.cpp
    src/player.cpp
    src/game.cpp
)

target_include_directories(ludo_core PUBLIC include)

if (MSVC)
    target_compile_options(ludo_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(ludo_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(ludo src/main.cpp)
target_link_libraries(ludo PRIVATE ludo_core)

add_executable(ludo_tests tests/ludo_tests.cpp)
target_link_libraries(ludo_tests PRIVATE ludo_core)

include(CTest)
if (BUILD_TESTING)
    add_test(NAME ludo_tests COMMAND ludo_tests)
endif()
