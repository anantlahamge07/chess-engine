cmake_minimum_required(VERSION 3.16)
project(ChessEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # helps VS Code find your headers

# The engine itself, as a library
add_library(engine
    src/core/square.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/movegen/move_generator.cpp
)
target_include_directories(engine PUBLIC include)
target_compile_options(engine PRIVATE -Wall -Wextra)

# The program you run
add_executable(chess main.cpp)
target_link_libraries(chess PRIVATE engine)