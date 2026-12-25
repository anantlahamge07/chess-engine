#pragma once
//  Shared test helpers: square/move conversion, building positions, and
//  runIsolated(), which runs every test in its own child process with a
//  time limit of 2 seconds by default (Linux/macOS only, uses fork). Tests
//  that are slow on purpose can pass a longer limit. A test that hangs is
//  reported as HANG, one that crashes as CRASH, and all other tests still run.

#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include <csignal>
#include <sys/wait.h>
#include <unistd.h>

#include "core/position.hpp"
#include "movegen/move_generator.hpp"

//  Helpers

// "e4" -> SquareIndex (a1 = 0, h8 = 63)
inline SquareIndex sq(const std::string& name) {
    int file = name[0] - 'a';
    int rank = name[1] - '1';
    return SquareIndex{ static_cast<uint8_t>(rank * 8 + file) };
}

// SquareIndex -> "e4" (prints "??" for anything outside the board)
inline std::string squareToString(SquareIndex s) {
    if (s.square > 63) return "??";
    std::string result;
    result += static_cast<char>('a' + s.square % 8);
    result += static_cast<char>('1' + s.square / 8);
    return result;
}

// Move -> "e2e4", promotions get a suffix: "e7e8q"
inline std::string moveToString(const Move& move) {
    std::string result = squareToString(move.from) + squareToString(move.to);
    switch (move.promotion) {
        case PieceType::QUEEN:  result += 'q'; break;
        case PieceType::ROOK:   result += 'r'; break;
        case PieceType::BISHOP: result += 'b'; break;
        case PieceType::KNIGHT: result += 'n'; break;
        default: break;
    }
    return result;
}

// 'N' -> white knight, 'n' -> black knight, ...
inline Piece charToPiece(char c) {
    Color color = (c >= 'a' && c <= 'z') ? Color::BLACK : Color::WHITE;
    PieceType type = PieceType::NONE;
    switch (c) {
        case 'P': case 'p': type = PieceType::PAWN;   break;
        case 'N': case 'n': type = PieceType::KNIGHT; break;
        case 'B': case 'b': type = PieceType::BISHOP; break;
        case 'R': case 'r': type = PieceType::ROOK;   break;
        case 'Q': case 'q': type = PieceType::QUEEN;  break;
        case 'K': case 'k': type = PieceType::KING;   break;
    }
    return Piece{ type, color };
}

struct Placement {
    char piece;          // uppercase = white, lowercase = black
    const char* square;  // e.g. "e4"
};

// Builds a position with only the given pieces on the board.
inline Position makePosition(std::initializer_list<Placement> pieces, Color sideToMove) {
    Position position;
    position.clearBoard();
    for (const Placement& p : pieces) {
        position.placePiece(charToPiece(p.piece), sq(p.square));
    }
    position.setSideToMove(sideToMove);
    return position;
}

// The net the tests use. NET_DIR comes from CMakeLists.txt. If the engine
// (main.cpp) gets a new net, change the file name here too.
inline const std::string NET_FILE = std::string(NET_DIR) + "/v13.bin";

inline int passed = 0;
inline int failed = 0;

// Runs one test body in a child process. The body returns true on success.
// The child is killed after `seconds` (default 2), so an endless loop can't
// block the other tests.
template <typename TestBody>
void runIsolated(const std::string& name, TestBody body, unsigned seconds = 2) {
    std::cout.flush();
    pid_t pid = fork();
    if (pid == 0) {                      // child: run the test
        alarm(seconds);
        bool ok = body();
        std::cout.flush();
        _exit(ok ? 0 : 1);
    }
    int status = 0;                      // parent: wait for the result
    waitpid(pid, &status, 0);
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        passed++;
        return;
    }
    failed++;
    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        if (sig == SIGALRM) {
            std::cout << "[HANG] " << name << " (did not finish within " << seconds
                      << " seconds, endless loop?)\n";
        } else {
            std::cout << "[CRASH] " << name << " (signal " << sig
                      << (sig == SIGSEGV ? ", segmentation fault: memory outside the array?" : "")
                      << ")\n";
        }
    }
}

// Compares the generated moves with the expected ones.
// If onlyFrom is given (e.g. "e2"), only moves starting on that square are checked.
inline void check(const std::string& name, const Position& position,
           std::vector<std::string> expected, const std::string& onlyFrom = "") {
  runIsolated(name, [&]() -> bool {

    Position copy = position;  // works whether the generator takes a const or non-const Position&
    std::vector<Move> moves = MoveGenerator::generatePseudoLegalMoves(copy);

    std::vector<std::string> actual;
    for (const Move& m : moves) {
        if (onlyFrom.empty() || squareToString(m.from) == onlyFrom) {
            actual.push_back(moveToString(m));
        }
    }

    std::sort(expected.begin(), expected.end());
    std::sort(actual.begin(), actual.end());

    if (expected == actual) {
        std::cout << "[PASS] " << name << " (" << actual.size() << " moves)\n";
        return true;
    }

    std::vector<std::string> missing, extra;
    std::set_difference(expected.begin(), expected.end(), actual.begin(), actual.end(),
                        std::back_inserter(missing));
    std::set_difference(actual.begin(), actual.end(), expected.begin(), expected.end(),
                        std::back_inserter(extra));

    std::cout << "[FAIL] " << name << "\n";
    std::cout << "       expected " << expected.size() << " moves, got " << actual.size() << "\n";
    std::cout << "       missing:";
    for (const auto& m : missing) std::cout << " " << m;
    std::cout << "\n       extra:  ";
    for (const auto& m : extra) std::cout << " " << m;
    std::cout << "\n";
    position.getBoard().printBoard();
    return false;
  });
}

// Checks that a specific move exists and carries the given flag.
inline void checkFlag(const std::string& name, const Position& position,
               const std::string& moveString, MoveFlags expectedFlag) {
  runIsolated(name, [&]() -> bool {
    Position copy = position;  // works whether the generator takes a const or non-const Position&
    for (const Move& m : MoveGenerator::generatePseudoLegalMoves(copy)) {
        if (moveToString(m) == moveString) {
            if (m.moveFlags == expectedFlag) {
                std::cout << "[PASS] " << name << "\n";
                return true;
            } else {
                std::cout << "[FAIL] " << name << ": " << moveString
                          << " exists but has the wrong flag (" << static_cast<int>(m.moveFlags)
                          << ", expected " << static_cast<int>(expectedFlag) << ")\n";
                return false;
            }
        }
    }
    std::cout << "[FAIL] " << name << ": move " << moveString << " was not generated\n";
    return false;
  });
}