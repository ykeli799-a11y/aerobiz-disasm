cmake_minimum_required(VERSION 3.20)
project(AerobizInspiredGame LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aerobiz_game_core
    src/game.cpp
    src/catalog.cpp
    src/rom_video.cpp
)
target_include_directories(aerobiz_game_core PUBLIC include)
target_compile_options(aerobiz_game_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(aerobiz_game src/main.cpp)
target_link_libraries(aerobiz_game PRIVATE aerobiz_game_core)

add_executable(aerobiz_vdp_render src/vdp_render_main.cpp)
target_link_libraries(aerobiz_vdp_render PRIVATE aerobiz_game_core)

enable_testing()
add_executable(aerobiz_game_tests tests/game_test.cpp)
target_link_libraries(aerobiz_game_tests PRIVATE aerobiz_game_core)
add_test(NAME modern_game_core_tests COMMAND aerobiz_game_tests)

add_executable(aerobiz_rom_video_tests tests/rom_video_test.cpp)
target_link_libraries(aerobiz_rom_video_tests PRIVATE aerobiz_game_core)
add_test(NAME modern_game_rom_video_tests COMMAND aerobiz_rom_video_tests)
