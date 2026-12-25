cmake_minimum_required(VERSION 3.16)
project(ChessEngine LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(engine
    src/core/square.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/movegen/move_generator.cpp
    src/perft/perft.cpp
    src/eval/evaluate.cpp
    src/search/negamax.cpp
    src/uci/uci_helpers.cpp
    src/search/alphabeta.cpp
    src/core/zobrist.cpp
    src/search/tt.cpp
    src/eval/nnue.cpp
    src/eval/activation.cpp
)
target_include_directories(engine PUBLIC include)
target_compile_options(engine PRIVATE -Wall -Wextra -march=native)

add_executable(chess main.cpp)
target_compile_definitions(chess PRIVATE NET_DIR="${CMAKE_SOURCE_DIR}/nets")
target_link_libraries(chess PRIVATE engine)

add_executable(tests
    tests/testMain.cpp
    tests/basicTests.cpp
    tests/fenTests.cpp
    tests/specialMoveTests.cpp
    tests/makeMoveTests.cpp
    tests/undoMoveTests.cpp
    tests/attackTests.cpp
    tests/legalMoveTests.cpp
    tests/perftTests.cpp
    tests/evalTests.cpp
    tests/evalSmarterTests.cpp
    tests/searchTests.cpp
    tests/moveToStringTests.cpp
    tests/stringToMoveTests.cpp
    tests/alphaBetaTests.cpp
    tests/nullMoveTests.cpp
    tests/nnueTests.cpp
)
target_compile_definitions(tests PRIVATE NET_DIR="${CMAKE_SOURCE_DIR}/nets")
target_link_libraries(tests PRIVATE engine)

# speed benchmark (see bench/bench.cpp)
add_executable(bench bench/bench.cpp)
target_link_libraries(bench PRIVATE engine)