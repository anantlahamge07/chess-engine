// ============================================================================
//  Legal move tests  (MoveGenerator::pseudoSafeMoves)
//
//  pseudoSafeMoves(position) must return exactly the legal moves: the
//  pseudo-legal moves that don't leave the own king in check, and castling
//  only if the king is not in check and doesn't pass through or land on an
//  attacked square.
//
//  Every test also checks that the position is exactly the same after the
//  call as before (board, side to move, castling rights, en passant square,
//  move counters), because pseudoSafeMoves makes and undoes moves on it.
//
//  Groups:
//    1. fixed positions (pins, checks, king safety, mate and stalemate,
//       en passant, promotion, reference positions): the full list of legal
//       moves, generated with the python-chess library
//    2. castling legality (out of / through / into check). These need item 2
//       of the README's "Next" list, so they may fail until that is done.
//    3. every move, several moves deep: at every position on the way,
//       pseudoSafeMoves is compared with a slow but simple rule check built
//       on makeMove, undoMove and isSquareAttacked
//
//  These tests use fen(), makeMove, undoMove and isSquareAttacked, so their
//  tests have to pass first.
// ============================================================================

#include "test_helpers.hpp"

#include <optional>
#include <sstream>

namespace {

// ---------------------------------------------------------------------------
//  Comparing positions
// ---------------------------------------------------------------------------

std::string pieceName(const Position& position, SquareIndex square) {
    Piece piece = position.getBoard().retrievePiece(square);
    if (piece.type == PieceType::NONE) return "empty";
    const char* letters = " PNBRQK";  // indexed by PieceType: NONE, PAWN, ..., KING
    char letter = letters[static_cast<int>(piece.type)];
    if (piece.color == Color::BLACK) letter = static_cast<char>(letter - 'A' + 'a');
    return std::string(1, letter);
}

// Lists every field in which `after` differs from `before`.
std::vector<std::string> positionChanges(const Position& before, const Position& after) {
    std::vector<std::string> result;
    auto compare = [&](const std::string& what, const std::string& expected, const std::string& actual) {
        if (expected != actual) result.push_back(what + ": was " + expected + ", now " + actual);
    };
    for (uint8_t i = 0; i < 64; i++) {
        SquareIndex square{i};
        compare(squareToString(square), pieceName(before, square), pieceName(after, square));
    }
    auto side = [](Color c) { return std::string(c == Color::WHITE ? "white" : "black"); };
    compare("side to move", side(before.getSideToMove()), side(after.getSideToMove()));
    compare("castling rights", std::to_string(before.getCastlingRights()),
            std::to_string(after.getCastlingRights()));
    compare("en passant square", std::to_string(before.getEnPassantSquare().square),
            std::to_string(after.getEnPassantSquare().square));
    compare("halfmove clock", std::to_string(before.getHalfMoveCount()),
            std::to_string(after.getHalfMoveCount()));
    compare("fullmove number", std::to_string(before.getFullMoveCount()),
            std::to_string(after.getFullMoveCount()));
    return result;
}

std::vector<std::string> toStrings(const std::vector<Move>& moves) {
    std::vector<std::string> result;
    for (const Move& m : moves) result.push_back(moveToString(m));
    std::sort(result.begin(), result.end());
    return result;
}

std::string join(const std::vector<std::string>& items) {
    std::string result;
    for (const std::string& s : items) result += " " + s;
    return result;
}

// Fills `problems` with the moves that are missing or extra (duplicates count as extra).
void compareMoves(std::vector<std::string> expected, std::vector<std::string> actual,
                  std::vector<std::string>& problems) {
    std::sort(expected.begin(), expected.end());
    std::sort(actual.begin(), actual.end());
    if (expected == actual) return;
    std::vector<std::string> missing, extra;
    std::set_difference(expected.begin(), expected.end(), actual.begin(), actual.end(),
                        std::back_inserter(missing));
    std::set_difference(actual.begin(), actual.end(), expected.begin(), expected.end(),
                        std::back_inserter(extra));
    problems.push_back("expected " + std::to_string(expected.size()) + " moves, got "
                       + std::to_string(actual.size()));
    problems.push_back("missing:" + join(missing));
    problems.push_back("extra:  " + join(extra));
}

bool report(const std::string& name, const std::vector<std::string>& problems,
            const Position* position = nullptr) {
    if (problems.empty()) {
        std::cout << "[PASS] " << name << "\n";
        return true;
    }
    std::cout << "[FAIL] " << name << "\n";
    for (const std::string& p : problems) std::cout << "       " << p << "\n";
    if (position) position->getBoard().printBoard();
    return false;
}

// ---------------------------------------------------------------------------
//  1 + 2: fixed positions with the full list of legal moves
// ---------------------------------------------------------------------------

// expected: "e2e4 g1f3 ...", promotions with a suffix: "e7e8q". Castling is
// written as the king's move: "e1g1".
void checkLegal(const std::string& name, const std::string& fen, const std::string& expected) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return report(name, { "fen() rejected the test position: " + fen });
        const Position before = position;

        std::vector<std::string> actual = toStrings(MoveGenerator::pseudoSafeMoves(position));

        std::vector<std::string> expectedList;
        std::istringstream words(expected);
        for (std::string w; words >> w;) expectedList.push_back(w);

        std::vector<std::string> problems;
        compareMoves(expectedList, actual, problems);

        std::vector<std::string> changes = positionChanges(before, position);
        if (!changes.empty()) {
            problems.push_back("the position was changed by pseudoSafeMoves:");
            for (const std::string& c : changes) problems.push_back("  " + c);
        }
        if (!problems.empty()) problems.insert(problems.begin(), "fen: " + fen);
        return report(name, problems, &before);
    });
}

void testStartPosition() {
    checkLegal("start position (20)",
               "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
               "a2a3 a2a4 b1a3 b1c3 b2b3 b2b4 c2c3 c2c4 d2d3 d2d4 e2e3 e2e4 "
               "f2f3 f2f4 g1f3 g1h3 g2g3 g2g4 h2h3 h2h4");
}

void testPins() {
    checkLegal("pin: rook pinned on file can move along it (10)",
               "k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1",
               "e1d1 e1d2 e1f1 e1f2 e2e3 e2e4 e2e5 e2e6 e2e7 e2e8");
    checkLegal("pin: pinned knight cannot move (4)",
               "k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1",
               "e1d1 e1d2 e1f1 e1f2");
    checkLegal("pin: pinned bishop can only take the pinner (5)",
               "k7/8/8/8/8/2b5/3B4/4K3 w - - 0 1",
               "d2c3 e1d1 e1e2 e1f1 e1f2");
    checkLegal("pin: pawn pinned on file can still push (6)",
               "k3r3/8/8/8/8/8/4P3/4K3 w - - 0 1",
               "e1d1 e1d2 e1f1 e1f2 e2e3 e2e4");
    checkLegal("pin: pawn pinned diagonally can only take the pinner (5)",
               "k7/8/8/8/8/2b5/3P4/4K3 w - - 0 1",
               "d2c3 e1d1 e1e2 e1f1 e1f2");
    checkLegal("pin: pinned queen moves along the pin line (6)",
               "4k3/8/8/8/b7/8/2Q5/3K4 w - - 0 1",
               "c2a4 c2b3 d1c1 d1d2 d1e1 d1e2");
    checkLegal("pin: black rook pinned on file (10)",
               "4k3/4r3/8/8/8/8/8/K3R3 b - - 0 1",
               "e7e1 e7e2 e7e3 e7e4 e7e5 e7e6 e8d7 e8d8 e8f7 e8f8");
    checkLegal("pin: black knight pinned diagonally (13)",
               "8/8/2k5/3n4/8/8/8/K5B1 b - - 0 1",
               "c6b5 c6b7 c6c7 c6d6 c6d7 d5b4 d5b6 d5c3 d5c7 d5e3 d5e7 d5f4 "
               "d5f6");
    checkLegal("pin: piece between two enemy sliders is not pinned to anything (19)",
               "k7/8/8/8/r2R3r/8/8/4K3 w - - 0 1",
               "d4a4 d4b4 d4c4 d4d1 d4d2 d4d3 d4d5 d4d6 d4d7 d4d8 d4e4 d4f4 "
               "d4g4 d4h4 e1d1 e1d2 e1e2 e1f1 e1f2");
}

void testChecks() {
    checkLegal("check by rook: block, capture or move (3)",
               "4k3/8/8/8/8/8/3N4/r3K3 w - - 0 1",
               "d2b1 e1e2 e1f2");
    checkLegal("check by knight: no blocking possible (4)",
               "4k3/8/8/8/8/3n4/8/4KB2 w - - 0 1",
               "e1d1 e1d2 e1e2 f1d3");
    checkLegal("check by pawn: king takes the pawn (5)",
               "4k3/8/8/8/8/8/3p4/4K3 w - - 0 1",
               "e1d1 e1d2 e1e2 e1f1 e1f2");
    checkLegal("check by bishop: block or capture (6)",
               "4k3/8/8/8/1b6/8/8/RN2K3 w - - 0 1",
               "b1c3 b1d2 e1d1 e1e2 e1f1 e1f2");
    checkLegal("double check: only king moves (2)",
               "4k3/8/8/8/1b6/8/8/r3K2Q w - - 0 1",
               "e1e2 e1f2");
    checkLegal("check: king cannot retreat along the checking line (3)",
               "4k3/8/8/8/8/8/8/r3K3 w - - 0 1",
               "e1d2 e1e2 e1f2");
    checkLegal("check: black in check by queen (4)",
               "3qk3/8/8/1B6/8/8/8/4K3 b - - 0 1",
               "d8d7 e8e7 e8f7 e8f8");
}

void testKingSafety() {
    checkLegal("king: cannot step onto squares attacked by a pawn (4)",
               "4k3/8/8/8/8/3p4/8/4K3 w - - 0 1",
               "e1d1 e1d2 e1f1 e1f2");
    checkLegal("king: kings cannot stand next to each other (5)",
               "8/8/8/8/3k4/8/3K4/8 w - - 0 1",
               "d2c1 d2c2 d2d1 d2e1 d2e2");
    checkLegal("king: cannot capture a defended piece (1)",
               "4k3/8/8/8/1b6/8/3r4/4K3 w - - 0 1",
               "e1f1");
    checkLegal("king: black king avoids white pawn attacks (4)",
               "4k3/8/3P4/8/8/8/8/4K3 b - - 0 1",
               "e8d7 e8d8 e8f7 e8f8");
}

void testMateAndStalemate() {
    checkLegal("checkmate: back rank, no moves (0)",
               "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1",
               "");
    checkLegal("checkmate: fool's mate, no moves (0)",
               "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3",
               "");
    checkLegal("stalemate: no moves (0)",
               "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
               "");
    checkLegal("stalemate: only a pinned piece and a boxed king (0)",
               "k7/1nK5/1P6/3Q4/8/8/8/8 b - - 0 1",
               "");
}

void testEnPassant() {
    checkLegal("en passant: illegal because both pawns leave the rank (4)",
               "8/8/8/KPp4r/8/8/8/4k3 w - c6 0 2",
               "a5a4 a5a6 a5b6 b5b6");
    checkLegal("en passant: captures the checking pawn (8)",
               "8/8/8/3pP3/4K3/8/8/k7 w - d6 0 2",
               "e4d3 e4d4 e4d5 e4e3 e4f3 e4f4 e4f5 e5d6");
    checkLegal("en passant: pinned capturing pawn on diagonal (5)",
               "8/8/8/1b1pP3/8/8/8/k6K w - d6 0 2",
               "e5d6 e5e6 h1g1 h1g2 h1h2");
    checkLegal("en passant: black, illegal because of rank pin (6)",
               "8/8/8/8/R2Pp2k/8/8/4K3 b - d3 0 1",
               "e4e3 h4g3 h4g4 h4g5 h4h3 h4h5");
}

void testPromotion() {
    checkLegal("promotion: pinned pawn can only promote by taking the pinner (11)",
               "k2b4/4P3/5K2/8/8/8/8/8 w - - 0 1",
               "e7d8b e7d8n e7d8q e7d8r f6e5 f6e6 f6f5 f6f7 f6g5 f6g6 f6g7");
    checkLegal("promotion: blocks a check by promoting (9)",
               "1r2k3/P7/8/8/8/8/8/K7 w - - 0 1",
               "a1a2 a7a8b a7a8n a7a8q a7a8r a7b8b a7b8n a7b8q a7b8r");
}

void testReferencePositions() {
    checkLegal("reference: Kiwipete (48)",
               "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
               "a1b1 a1c1 a1d1 a2a3 a2a4 b2b3 c3a4 c3b1 c3b5 c3d1 d2c1 d2e3 "
               "d2f4 d2g5 d2h6 d5d6 d5e6 e1c1 e1d1 e1f1 e1g1 e2a6 e2b5 e2c4 "
               "e2d1 e2d3 e2f1 e5c4 e5c6 e5d3 e5d7 e5f7 e5g4 e5g6 f3d3 f3e3 "
               "f3f4 f3f5 f3f6 f3g3 f3g4 f3h3 f3h5 g2g3 g2g4 g2h3 h1f1 h1g1");
    checkLegal("reference: position 3 (14)",
               "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
               "a5a4 a5a6 b4a4 b4b1 b4b2 b4b3 b4c4 b4d4 b4e4 b4f4 e2e3 e2e4 "
               "g2g3 g2g4");
    checkLegal("reference: position 4 (6)",
               "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
               "b4c5 c4c5 d2d4 f1f2 f3d4 g1h1");
    checkLegal("reference: position 4 mirrored (6)",
               "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
               "b5c4 c5c4 d7d5 f6d5 f8f7 g8h8");
    checkLegal("reference: position 5 (44)",
               "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
               "a2a3 a2a4 b1a3 b1c3 b1d2 b2b3 b2b4 c1d2 c1e3 c1f4 c1g5 c1h6 "
               "c2c3 c4a6 c4b3 c4b5 c4d3 c4d5 c4e6 c4f7 d1d2 d1d3 d1d4 d1d5 "
               "d1d6 d7c8b d7c8n d7c8q d7c8r e1d2 e1f1 e1f2 e1g1 e2c3 e2d4 "
               "e2f4 e2g1 e2g3 g2g3 g2g4 h1f1 h1g1 h2h3 h2h4");
    checkLegal("reference: position 6 (46)",
               "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
               "a1a2 a1b1 a1c1 a1d1 a1e1 a3a4 b2b3 b2b4 c3a2 c3a4 c3b1 c3b5 "
               "c3d1 c3d5 c4a2 c4a6 c4b3 c4b5 c4d5 c4e6 c4f7 d3d4 e2d1 e2d2 "
               "e2e1 e2e3 f1b1 f1c1 f1d1 f1e1 f3d2 f3d4 f3e1 f3e5 f3h4 g1h1 "
               "g2g3 g5c1 g5d2 g5e3 g5f4 g5f6 g5h4 g5h6 h2h3 h2h4");
}

void testCastlingLegality() {
    checkLegal("castling: allowed when nothing is attacked (26)",
               "4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1 e1d1 "
               "e1d2 e1e2 e1f1 e1f2 e1g1 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 "
               "h1h7 h1h8");
    checkLegal("castling: not out of check (4)",
               "4r1k1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "e1d1 e1d2 e1f1 e1f2");
    checkLegal("castling: not through check on f1 (23)",
               "5rk1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1 e1d1 "
               "e1d2 e1e2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8");
    checkLegal("castling: not through check on d1 (23)",
               "3r2k1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1e2 e1f1 "
               "e1f2 e1g1 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8");
    checkLegal("castling: not into check on g1 (25)",
               "6r1/8/2k5/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1 e1d1 "
               "e1d2 e1e2 e1f1 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 "
               "h1h8");
    checkLegal("castling: not into check on c1 (25)",
               "2r3k1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d1 e1d2 "
               "e1e2 e1f1 e1f2 e1g1 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 "
               "h1h8");
    checkLegal("castling: allowed when only b1 is attacked (26)",
               "1r4k1/8/8/8/8/8/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1 e1d1 "
               "e1d2 e1e2 e1f1 e1f2 e1g1 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 "
               "h1h7 h1h8");
    checkLegal("castling: knight on e3 stops both sides (22)",
               "4k3/8/8/8/8/4n3/8/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d2 e1e2 "
               "e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8");
    checkLegal("castling: pawn on e2 stops both sides (22)",
               "4k3/8/8/8/8/8/4p3/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1d2 e1e2 "
               "e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8");
    checkLegal("castling: bishop attacking f1 stops kingside only (24)",
               "4k3/8/8/8/8/8/6b1/R3K2R w KQ - 0 1",
               "a1a2 a1a3 a1a4 a1a5 a1a6 a1a7 a1a8 a1b1 a1c1 a1d1 e1c1 e1d1 "
               "e1d2 e1e2 e1f2 h1f1 h1g1 h1h2 h1h3 h1h4 h1h5 h1h6 h1h7 h1h8");
    checkLegal("castling black: allowed when nothing is attacked (26)",
               "r3k2r/8/8/8/8/8/8/4K3 b kq - 0 1",
               "a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8c8 e8d7 "
               "e8d8 e8e7 e8f7 e8f8 e8g8 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 "
               "h8h6 h8h7");
    checkLegal("castling black: not out of check (4)",
               "r3k2r/8/8/8/8/8/8/4R1K1 b kq - 0 1",
               "e8d7 e8d8 e8f7 e8f8");
    checkLegal("castling black: not through check on f8 (23)",
               "r3k2r/8/8/8/8/8/8/5RK1 b kq - 0 1",
               "a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8c8 e8d7 "
               "e8d8 e8e7 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 h8h6 h8h7");
    checkLegal("castling black: not through check on d8 (23)",
               "r3k2r/8/8/8/8/8/8/3R2K1 b kq - 0 1",
               "a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8e7 e8f7 "
               "e8f8 e8g8 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 h8h6 h8h7");
    checkLegal("castling black: allowed when only b8 is attacked (26)",
               "r3k2r/8/8/8/8/8/8/1R4K1 b kq - 0 1",
               "a8a1 a8a2 a8a3 a8a4 a8a5 a8a6 a8a7 a8b8 a8c8 a8d8 e8c8 e8d7 "
               "e8d8 e8e7 e8f7 e8f8 e8g8 h8f8 h8g8 h8h1 h8h2 h8h3 h8h4 h8h5 "
               "h8h6 h8h7");
}

// ---------------------------------------------------------------------------
//  3: every move, several moves deep, against a simple rule check
// ---------------------------------------------------------------------------

// Finds the king of `color` by looking at all 64 squares (slow, but simple).
std::optional<SquareIndex> findKing(const Position& position, Color color) {
    for (uint8_t i = 0; i < 64; i++) {
        Piece piece = position.getBoard().retrievePiece(SquareIndex{i});
        if (piece.type == PieceType::KING && piece.color == color) return SquareIndex{i};
    }
    return std::nullopt;
}

Color opponent(Color color) {
    return color == Color::WHITE ? Color::BLACK : Color::WHITE;
}

// The rules, written as directly as possible. Leaves the position unchanged.
bool isLegalByTheRules(Position& position, const Move& move) {
    Color mover = position.getSideToMove();
    Color enemy = opponent(mover);
    if (move.moveFlags == MoveFlags::CASTLE) {
        SquareIndex passed{ static_cast<uint8_t>((move.from.square + move.to.square) / 2) };
        if (position.isSquareAttacked(move.from, enemy)) return false;  // out of check
        if (position.isSquareAttacked(passed, enemy)) return false;     // through check
    }
    std::optional<UndoInfo> undo = position.makeMove(move);
    if (!undo.has_value()) return false;
    std::optional<SquareIndex> king = findKing(position, mover);
    bool legal = !king.has_value() || !position.isSquareAttacked(*king, enemy);
    position.undoMove(move, *undo);
    return legal;
}

// Compares pseudoSafeMoves with the rule check at this position, then goes
// one move deeper for every legal move. Stops at the first problem.
bool everyPositionMatches(Position& position, int depth, const std::string& path,
                          std::vector<std::string>& problems) {
    const Position before = position;

    std::vector<Move> legal = MoveGenerator::pseudoSafeMoves(position);

    std::vector<std::string> changes = positionChanges(before, position);
    if (!changes.empty()) {
        problems.push_back("the position was changed by pseudoSafeMoves after:" + path);
        for (const std::string& c : changes) problems.push_back("  " + c);
        return false;
    }

    Position copy = position;
    std::vector<std::string> expected;
    for (const Move& move : MoveGenerator::generatePseudoLegalMoves(copy)) {
        if (isLegalByTheRules(position, move)) expected.push_back(moveToString(move));
    }
    compareMoves(expected, toStrings(legal), problems);
    if (!problems.empty()) {
        problems.insert(problems.begin(), "wrong moves after:" + (path.empty() ? " (start)" : path));
        return false;
    }

    if (depth <= 1) return true;
    for (const Move& move : legal) {
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) {
            problems.push_back("makeMove returned nullopt for" + path + " " + moveToString(move));
            return false;
        }
        bool ok = everyPositionMatches(position, depth - 1, path + " " + moveToString(move), problems);
        position.undoMove(move, *undo);
        if (!ok) return false;
    }
    return true;
}

void checkEveryPosition(const std::string& name, const std::string& fen, int depth) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return report(name, { "fen() rejected the test position: " + fen });
        std::vector<std::string> problems;
        everyPositionMatches(position, depth, "", problems);
        return report(name, problems);
    });
}

void testEveryPosition() {
    checkEveryPosition("every position: start position, 3 deep",
                       "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3);
    checkEveryPosition("every position: Kiwipete, 2 deep",
                       "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2);
    checkEveryPosition("every position: position 3 (en passant, rook checks), 4 deep",
                       "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4);
    checkEveryPosition("every position: position 4 (checks, promotions), 2 deep",
                       "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 2);
    checkEveryPosition("every position: position 5, 2 deep",
                       "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 2);
    checkEveryPosition("every position: rooks and kings only (castling), 3 deep",
                       "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", 3);
}

} // namespace

void runLegalMoveTests() {
    testStartPosition();
    testPins();
    testChecks();
    testKingSafety();
    testMateAndStalemate();
    testEnPassant();
    testPromotion();
    testReferencePositions();
    std::cout << "  (castling legality: needs \"not out of, through or into check\")\n";
    testCastlingLegality();
    testEveryPosition();
}