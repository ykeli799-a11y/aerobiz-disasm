cmake_minimum_required(VERSION 3.20)
project(AerobizInspiredGame LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aerobiz_game_core src/game.cpp src/catalog.cpp)
target_include_directories(aerobiz_game_core PUBLIC include)
target_compile_options(aerobiz_game_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(aerobiz_game src/main.cpp)
target_link_libraries(aerobiz_game PRIVATE aerobiz_game_core)

enable_testing()
add_executable(aerobiz_game_tests tests/game_test.cpp)
target_link_libraries(aerobiz_game_tests PRIVATE aerobiz_game_core)
add_test(NAME modern_game_core_tests COMMAND aerobiz_game_tests)
