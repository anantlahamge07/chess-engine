//  Test runner: runs all test groups and prints a summary.
//  Build and run:  cmake --build build && ./build/tests

#include "test_helpers.hpp"
#include "../include/core/zobrist.hpp"
#include "../include/search/tt.hpp"
#include "../include/search/alphabeta.hpp"
#include "../include/eval/nnue.hpp"

void runMoveGenTests();
void runFenTests();
void runSpecialMoveTests();
void runMakeMoveTests();
void runUndoMoveTests();
void runAttackTests();
void runLegalMoveTests();
void runPerftTests();
void runEvalTests();
void runSearchTests();
void runMoveToStringTests();
void runStringToMoveTests();
void runAlphaBetaTests();
void runEvalSmarterTests();
void runNullMoveTests();
void runNnueTests();

int main() {
    Zobrist::init(); // initialize the Zobrist keys in the beginning
    tt.resize(16);   // the search probes the transposition table, so it needs a size (main.cpp does the same)
    AlphaBeta::computeLogValues(); // fillup the log values
    NNUE nnue;
    if (!nnue.weightLoader(NET_FILE)) { // the search evaluates with the net, so without it many tests fail
        std::cout << "[FAIL] could not load the net " << NET_FILE << "\n";
        failed++;
    }
    std::cout << "--- move generator ---\n";
    runMoveGenTests();
    std::cout << "\n--- FEN ---\n";
    runFenTests();
    std::cout << "\n--- special moves (castling, en passant) ---\n";
    runSpecialMoveTests();
    std::cout << "\n--- makeMove ---\n";
    runMakeMoveTests();
    std::cout << "\n--- undoMove ---\n";
    runUndoMoveTests();
    std::cout << "\n--- isSquareAttacked ---\n";
    runAttackTests();
    std::cout << "\n--- legal moves (pseudoSafeMoves) ---\n";
    runLegalMoveTests();
    std::cout << "\n--- perft ---\n";
    runPerftTests();
    std::cout << "\n--- evaluation ---\n";
    runEvalTests();
    std::cout << "\n--- search (negamax) ---\n";
    runSearchTests();
    std::cout << "\n--- uci (MoveToString) ---\n";
    runMoveToStringTests();
    std::cout << "\n--- uci (stringToMove) ---\n";
    runStringToMoveTests();
    std::cout << "\n--- search (alphaBeta vs negamax) ---\n";
    runAlphaBetaTests();
    std::cout << "\n--- evaluation ---\n";
    runEvalSmarterTests();
    std::cout << "\n--- null move ---\n";
    runNullMoveTests();
    std::cout << "\n--- NNUE ---\n";
    runNnueTests();
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}