// ============================================================================
//  Test runner: runs all test groups and prints a summary.
//  Build and run:  cmake --build build && ./build/tests
// ============================================================================

#include "test_helpers.hpp"

void runMoveGenTests();
void runFenTests();
void runSpecialMoveTests();
void runMakeMoveTests();

int main() {
    std::cout << "--- move generator ---\n";
    runMoveGenTests();
    std::cout << "\n--- FEN ---\n";
    runFenTests();
    std::cout << "\n--- special moves (castling, en passant) ---\n";
    runSpecialMoveTests();
    std::cout << "\n--- makeMove ---\n";
    runMakeMoveTests();

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}