cmake_minimum_required(VERSION 3.20)
project(AerobizOriginalPort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aerobiz_m68k_arithmetic
    src/m68k_arithmetic.cpp
)
target_include_directories(aerobiz_m68k_arithmetic PUBLIC include)
target_compile_options(aerobiz_m68k_arithmetic PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_executable(aerobiz_m68k_arithmetic_tests tests/m68k_arithmetic_test.cpp)
target_link_libraries(aerobiz_m68k_arithmetic_tests PRIVATE aerobiz_m68k_arithmetic)
add_test(NAME original_68000_arithmetic_tests COMMAND aerobiz_m68k_arithmetic_tests)
