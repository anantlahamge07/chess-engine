//  moveToString tests  (Move -> UCI text such as "e2e4" or "e7e8q")
//
//  UCI writes a move in long algebraic notation: the from square, the to
//  square, and for a promotion one lowercase letter (q, r, b, n). Nothing
//  else is written: castling is the king's move ("e1g1"), en passant is just
//  the pawn's move ("e5d6"), and a double pawn push is plain "e2e4".
//
//  ADAPT: these tests assume
//      #include "uci/uci.hpp"
//      std::string uciHelpers::moveToString(const Move& move);
//  If your header, namespace or function name is different, change only the
//  #include and the one line in engineMoveToString() below.
//
//  Note: tests/test_helpers.hpp also has a moveToString (in the global
//  namespace). If you put yours in the global namespace too, the two clash;
//  in that case delete the one in test_helpers.hpp and include your header
//  there instead.
//
//  Groups:
//    1. plain moves, built by hand (no position, no move generator)
//    2. every from square and every to square (all 64 x 64 pairs)
//    3. flags add nothing: castling, en passant, double pawn push
//    4. promotions: all four pieces, both colors, with and without capture
//    5. all legal moves of real positions, compared with python-chess

#include "test_helpers.hpp"
#include "uci/uci_helpers.hpp"

#include <set>

namespace {

// The engine's function under test. Change this line if your name differs.
std::string engineMoveToString(const Move& move) {
    return uciHelpers::moveToString(move);
}

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

bool fail(const std::string& name, const std::string& message) {
    std::cout << "[FAIL] " << name << "\n       " << message << "\n";
    return false;
}

Move makeMove(const std::string& from, const std::string& to,
              MoveFlags flags = MoveFlags::NONE, PieceType promotion = PieceType::NONE) {
    return Move{ .from = sq(from), .to = sq(to), .promotion = promotion, .moveFlags = flags };
}

// Checks one hand-built move against the expected text.
void checkText(const std::string& name, const Move& move, const std::string& expected) {
    runIsolated(name, [&]() -> bool {
        std::string actual = engineMoveToString(move);
        if (actual == expected) return pass(name + " (" + actual + ")");
        return fail(name, "expected \"" + expected + "\", got \"" + actual + "\"");
    });
}

// Compares the text of every legal move with the list from python-chess.
void checkPosition(const std::string& name, const std::string& fen,
                   const std::vector<std::string>& expectedList) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return fail(name, "fen() rejected the test position: " + fen);

        std::multiset<std::string> actual;
        for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
            actual.insert(engineMoveToString(move));
        }
        std::multiset<std::string> expected(expectedList.begin(), expectedList.end());
        if (actual == expected) return pass(name + " (" + std::to_string(actual.size()) + " moves)");

        std::string missing, extra;
        for (const auto& m : expected) if (!actual.count(m)) missing += " " + m;
        for (const auto& m : actual) {
            if (!expected.count(m)) extra += " \"" + m + "\"";
            else if (actual.count(m) > expected.count(m)) extra += " " + m + " (twice)";
        }
        return fail(name, "expected " + std::to_string(expected.size()) + " moves, got "
                          + std::to_string(actual.size()) + "\n       missing:" + missing
                          + "\n       extra:  " + extra);
    });
}

// ---------------------------------------------------------------------------
// 1. plain moves

void plainMoveTests() {
    checkText("pawn push e2e3", makeMove("e2", "e3"), "e2e3");
    checkText("knight g1f3", makeMove("g1", "f3"), "g1f3");
    checkText("black knight b8c6", makeMove("b8", "c6"), "b8c6");
    checkText("long diagonal a1h8", makeMove("a1", "h8"), "a1h8");
    checkText("long diagonal h8a1", makeMove("h8", "a1"), "h8a1");
    checkText("other diagonal h1a8", makeMove("h1", "a8"), "h1a8");
    checkText("a-file a1a8", makeMove("a1", "a8"), "a1a8");
    checkText("h-file h8h1", makeMove("h8", "h1"), "h8h1");
    checkText("first rank a1h1", makeMove("a1", "h1"), "a1h1");
    checkText("capture d4e5", makeMove("d4", "e5"), "d4e5");

    runIsolated("output is exactly 4 lowercase characters for a normal move", [&]() -> bool {
        const std::string name = "output is exactly 4 lowercase characters for a normal move";
        std::string s = engineMoveToString(makeMove("b1", "c3"));
        if (s.size() != 4) return fail(name, "got \"" + s + "\" (length " + std::to_string(s.size()) + ")");
        for (char c : s) {
            if (!((c >= 'a' && c <= 'h') || (c >= '1' && c <= '8')))
                return fail(name, "got \"" + s + "\", which contains '" + std::string(1, c) + "'");
        }
        return pass(name);
    });
}

// ---------------------------------------------------------------------------
// 2. every square

void everySquareTests() {
    runIsolated("all 64 x 64 from/to pairs", [&]() -> bool {
        const std::string name = "all 64 x 64 from/to pairs";
        int wrong = 0;
        std::string firstProblems;
        for (uint8_t from = 0; from < 64; from++) {
            for (uint8_t to = 0; to < 64; to++) {
                Move move{ .from = SquareIndex{from}, .to = SquareIndex{to},
                           .promotion = PieceType::NONE, .moveFlags = MoveFlags::NONE };
                std::string expected;
                expected += static_cast<char>('a' + from % 8);
                expected += static_cast<char>('1' + from / 8);
                expected += static_cast<char>('a' + to % 8);
                expected += static_cast<char>('1' + to / 8);
                std::string actual = engineMoveToString(move);
                if (actual != expected) {
                    if (wrong < 5) firstProblems += "\n       index " + std::to_string(from) + " -> "
                                                    + std::to_string(to) + ": expected " + expected
                                                    + ", got \"" + actual + "\"";
                    wrong++;
                }
            }
        }
        if (wrong == 0) return pass(name);
        return fail(name, std::to_string(wrong) + " of 4096 wrong, first ones:" + firstProblems);
    });
}

// ---------------------------------------------------------------------------
// 3. flags

void flagTests() {
    checkText("double pawn push e2e4", makeMove("e2", "e4", MoveFlags::DOUBLE_PAWN_PUSH), "e2e4");
    checkText("black double pawn push d7d5", makeMove("d7", "d5", MoveFlags::DOUBLE_PAWN_PUSH), "d7d5");
    checkText("white short castling is the king's move e1g1", makeMove("e1", "g1", MoveFlags::CASTLE), "e1g1");
    checkText("white long castling is the king's move e1c1", makeMove("e1", "c1", MoveFlags::CASTLE), "e1c1");
    checkText("black short castling e8g8", makeMove("e8", "g8", MoveFlags::CASTLE), "e8g8");
    checkText("black long castling e8c8", makeMove("e8", "c8", MoveFlags::CASTLE), "e8c8");
    checkText("white en passant e5d6", makeMove("e5", "d6", MoveFlags::EN_PASSANT), "e5d6");
    checkText("black en passant d4e3", makeMove("d4", "e3", MoveFlags::EN_PASSANT), "d4e3");
}

// ---------------------------------------------------------------------------
// 4. promotions

void promotionTests() {
    checkText("promotion to queen e7e8q", makeMove("e7", "e8", MoveFlags::PROMOTION, PieceType::QUEEN), "e7e8q");
    checkText("promotion to rook e7e8r", makeMove("e7", "e8", MoveFlags::PROMOTION, PieceType::ROOK), "e7e8r");
    checkText("promotion to bishop e7e8b", makeMove("e7", "e8", MoveFlags::PROMOTION, PieceType::BISHOP), "e7e8b");
    checkText("promotion to knight e7e8n", makeMove("e7", "e8", MoveFlags::PROMOTION, PieceType::KNIGHT), "e7e8n");

    // black promotions are lowercase too (UCI never uses uppercase letters)
    checkText("black promotion to queen a2a1q", makeMove("a2", "a1", MoveFlags::PROMOTION, PieceType::QUEEN), "a2a1q");
    checkText("black promotion to rook a2a1r", makeMove("a2", "a1", MoveFlags::PROMOTION, PieceType::ROOK), "a2a1r");
    checkText("black promotion to bishop a2a1b", makeMove("a2", "a1", MoveFlags::PROMOTION, PieceType::BISHOP), "a2a1b");
    checkText("black promotion to knight a2a1n", makeMove("a2", "a1", MoveFlags::PROMOTION, PieceType::KNIGHT), "a2a1n");

    checkText("capture promotion b7a8q", makeMove("b7", "a8", MoveFlags::PROMOTION, PieceType::QUEEN), "b7a8q");
    checkText("black capture promotion g2h1n", makeMove("g2", "h1", MoveFlags::PROMOTION, PieceType::KNIGHT), "g2h1n");
    checkText("corner promotion h7h8q", makeMove("h7", "h8", MoveFlags::PROMOTION, PieceType::QUEEN), "h7h8q");
}

// ---------------------------------------------------------------------------
// 5. real positions (expected lists from python-chess)

void positionTests() {
    checkPosition("starting position",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        {"a2a3","a2a4","b1a3","b1c3","b2b3","b2b4","c2c3","c2c4","d2d3","d2d4","e2e3","e2e4",
         "f2f3","f2f4","g1f3","g1h3","g2g3","g2g4","h2h3","h2h4"});

    checkPosition("Kiwipete, white (both castlings)",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        {"a1b1","a1c1","a1d1","a2a3","a2a4","b2b3","c3a4","c3b1","c3b5","c3d1","d2c1","d2e3",
         "d2f4","d2g5","d2h6","d5d6","d5e6","e1c1","e1d1","e1f1","e1g1","e2a6","e2b5","e2c4",
         "e2d1","e2d3","e2f1","e5c4","e5c6","e5d3","e5d7","e5f7","e5g4","e5g6","f3d3","f3e3",
         "f3f4","f3f5","f3f6","f3g3","f3g4","f3h3","f3h5","g2g3","g2g4","g2h3","h1f1","h1g1"});

    checkPosition("Kiwipete, black (both castlings)",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1",
        {"a6b5","a6b7","a6c4","a6c8","a6d3","a6e2","a8b8","a8c8","a8d8","b4b3","b4c3","b6a4",
         "b6c4","b6c8","b6d5","c7c5","c7c6","d7d6","e6d5","e7c5","e7d6","e7d8","e7f8","e8c8",
         "e8d8","e8f8","e8g8","f6d5","f6e4","f6g4","f6g8","f6h5","f6h7","g6g5","g7f8","g7h6",
         "h3g2","h8f8","h8g8","h8h4","h8h5","h8h6","h8h7"});

    checkPosition("white promotions, with and without capture",
        "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N w - - 0 1",
        {"b7a8b","b7a8n","b7a8q","b7a8r","b7b8b","b7b8n","b7b8q","b7b8r","b7c8b","b7c8n",
         "b7c8q","b7c8r","e2d1","e2d2","e2d3","e2e3","e2f2","e2f3","f1d2","f1e3","f1g3",
         "f1h2","h1f2","h1g3"});

    checkPosition("black promotions, with and without capture",
        "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1",
        {"a8b6","a8c7","c8a7","c8b6","c8d6","c8e7","d7c6","d7c7","d7d6","d7e6","d7e7","d7e8",
         "g2f1b","g2f1n","g2f1q","g2f1r","g2g1b","g2g1n","g2g1q","g2g1r","g2h1b","g2h1n",
         "g2h1q","g2h1r"});

    checkPosition("en passant e5f6",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
        {"a2a3","a2a4","b1a3","b1c3","b2b3","b2b4","c2c3","c2c4","d1e2","d1f3","d1g4","d1h5",
         "d2d3","d2d4","e1e2","e5e6","e5f6","f1a6","f1b5","f1c4","f1d3","f1e2","f2f3","f2f4",
         "g1e2","g1f3","g1h3","g2g3","g2g4","h2h3","h2h4"});
}

} // namespace

void runMoveToStringTests() {
    plainMoveTests();
    everySquareTests();
    flagTests();
    promotionTests();
    positionTests();
}