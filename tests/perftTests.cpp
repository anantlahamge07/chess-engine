// ============================================================================
//  Perft tests  (perft(Position&, int depth) from include/perft/perft.hpp)
//
//  perft counts the positions reached after exactly `depth` moves. The
//  expected numbers are the well-known reference values (chessprogramming
//  wiki) or were computed with the python-chess library.
//
//  Groups:
//    1. basics: depth 0, checkmate, stalemate, the position is unchanged
//       afterwards, two calls give the same result
//    2. the start position and the five standard reference positions
//    3. small positions that each test one tricky rule (en passant pins,
//       castling that gives check, promotions, ...)
//
//  Every test runs with the usual 2-second limit, so the depths are kept
//  small. Deeper runs (start position depth 5 = 4,865,609 and so on) are
//  better done from main.cpp. A wrong number here: use divide and compare
//  with Stockfish ("go perft N") to find the move where it goes wrong.
// ============================================================================

#include "test_helpers.hpp"
#include "perft/perft.hpp"

#include <cstdint>

namespace {

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
const std::string POSITION_3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
const std::string POSITION_4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
const std::string POSITION_5 = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8";
const std::string POSITION_6 = "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10";

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

bool fail(const std::string& name, const std::string& message) {
    std::cout << "[FAIL] " << name << "\n       " << message << "\n";
    return false;
}

// Runs perft on `fen` and compares the result with `expected`.
void checkPerft(const std::string& name, const std::string& fen, int depth, uint64_t expected) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return fail(fullName, "fen() rejected the test position: " + fen);
        uint64_t actual = perft(position, depth);
        if (actual == expected) return pass(fullName);
        return fail(fullName, "expected " + std::to_string(expected) + ", got " + std::to_string(actual)
                              + "\n       fen: " + fen);
    });
}

// Describes everything about the position, so two positions can be compared.
std::string describe(const Position& position) {
    std::string result;
    for (uint8_t i = 0; i < 64; i++) {
        Piece piece = position.getBoard().retrievePiece(SquareIndex{i});
        result += std::to_string(static_cast<int>(piece.type));
        if (piece.type != PieceType::NONE) result += piece.color == Color::WHITE ? "w" : "b";
        result += ",";
    }
    result += " side " + std::string(position.getSideToMove() == Color::WHITE ? "white" : "black");
    result += " castling " + std::to_string(position.getCastlingRights());
    result += " ep " + std::to_string(position.getEnPassantSquare().square);
    result += " halfmove " + std::to_string(position.getHalfMoveCount());
    result += " fullmove " + std::to_string(position.getFullMoveCount());
    return result;
}

// ---------------------------------------------------------------------------
//  1. Basics
// ---------------------------------------------------------------------------

void testBasics() {
    checkPerft("depth 0 is always 1 (start position)", START, 0, 1);
    checkPerft("depth 0 is always 1 (checkmate)", "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1", 0, 1);
    checkPerft("checkmate has no continuations", "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1", 1, 0);
    checkPerft("checkmate has no continuations", "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1", 3, 0);
    checkPerft("stalemate has no continuations", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 1, 0);
    checkPerft("stalemate has no continuations", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 2, 0);
    checkPerft("a mating move adds 0 at depth 2 (Qh4# in the fool's mate position)",
               "rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq - 0 2", 2, 575);

    for (const std::string& fen : { START, KIWIPETE, POSITION_4 }) {
        std::string name = "position is unchanged after perft depth 3: " + fen;
        runIsolated(name, [&]() -> bool {
            Position position;
            if (!position.fen(fen)) return fail(name, "fen() rejected the test position");
            std::string before = describe(position);
            perft(position, 3);
            if (describe(position) != before) return fail(name, "the position was changed by perft");
            return pass(name);
        });
    }

    std::string name = "two calls in a row give the same result (Kiwipete, depth 2)";
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(KIWIPETE)) return fail(name, "fen() rejected the test position");
        uint64_t first = perft(position, 2);
        uint64_t second = perft(position, 2);
        if (first != second) {
            return fail(name, "first call " + std::to_string(first) + ", second call " + std::to_string(second));
        }
        return pass(name);
    });
}

// ---------------------------------------------------------------------------
//  2. Start position and reference positions
// ---------------------------------------------------------------------------

void testReferencePositions() {
    checkPerft("start position", START, 1, 20);
    checkPerft("start position", START, 2, 400);
    checkPerft("start position", START, 3, 8902);
    checkPerft("start position", START, 4, 197281);

    checkPerft("Kiwipete", KIWIPETE, 1, 48);
    checkPerft("Kiwipete", KIWIPETE, 2, 2039);
    checkPerft("Kiwipete", KIWIPETE, 3, 97862);

    checkPerft("position 3", POSITION_3, 1, 14);
    checkPerft("position 3", POSITION_3, 2, 191);
    checkPerft("position 3", POSITION_3, 3, 2812);
    checkPerft("position 3", POSITION_3, 4, 43238);

    checkPerft("position 4", POSITION_4, 1, 6);
    checkPerft("position 4", POSITION_4, 2, 264);
    checkPerft("position 4", POSITION_4, 3, 9467);
    checkPerft("position 4", POSITION_4, 4, 422333);

    checkPerft("position 5", POSITION_5, 1, 44);
    checkPerft("position 5", POSITION_5, 2, 1486);
    checkPerft("position 5", POSITION_5, 3, 62379);

    checkPerft("position 6", POSITION_6, 1, 46);
    checkPerft("position 6", POSITION_6, 2, 2079);
    checkPerft("position 6", POSITION_6, 3, 89890);
}

// ---------------------------------------------------------------------------
//  3. Small positions for single rules
// ---------------------------------------------------------------------------

void testSpecialPositions() {
    checkPerft("en passant: illegal because it exposes the king on the rank",
               "3k4/3p4/8/K1P4r/8/8/8/8 b - - 0 1", 5, 185429);
    checkPerft("en passant: illegal because of a diagonal pin",
               "8/8/4k3/8/2p5/8/B2P2K1/8 w - - 0 1", 5, 135655);
    checkPerft("en passant: the capture gives check",
               "8/8/1k6/2b5/2pP4/8/5K2/8 b - d3 0 1", 5, 206379);
    checkPerft("castling: kingside castling gives check",
               "5k2/8/8/8/8/8/8/4K2R w K - 0 1", 5, 120330);
    checkPerft("castling: queenside castling gives check",
               "3k4/8/8/8/8/8/8/R3K3 w Q - 0 1", 5, 141077);
    checkPerft("castling: rights are lost when rooks are captured",
               "r3k2r/1b4bq/8/8/8/8/7B/R3K2R w KQkq - 0 1", 3, 27826);
    checkPerft("castling: blocked by attacked squares",
               "r3k2r/8/3Q4/8/8/5q2/8/R3K2R b KQkq - 0 1", 3, 50509);
    checkPerft("promotion out of check",
               "2K2r2/4P3/8/8/8/8/8/3k4 w - - 0 1", 5, 266199);
    checkPerft("discovered check",
               "8/8/1P2K3/8/2n5/1q6/8/5k2 b - - 0 1", 4, 31961);
    checkPerft("promotion gives check",
               "4k3/1P6/8/8/8/8/K7/8 w - - 0 1", 6, 217342);
    checkPerft("underpromotion gives check",
               "8/P1k5/K7/8/8/8/8/8 w - - 0 1", 6, 92683);
    checkPerft("self stalemate",
               "K1k5/8/P7/8/8/8/8/8 w - - 0 1", 6, 2217);
    checkPerft("stalemate and checkmate",
               "8/k1P5/8/1K6/8/8/8/8 w - - 0 1", 6, 43261);
    checkPerft("double check",
               "8/8/2k5/5q2/5n2/8/5K2/8 b - - 0 1", 4, 23527);
}

} // namespace

void runPerftTests() {
    testBasics();
    testReferencePositions();
    testSpecialPositions();
}