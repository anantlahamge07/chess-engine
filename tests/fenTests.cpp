// ============================================================================
//  FEN tests
//
//  Paste this block into main.cpp, below the move generator tests and above
//  main(), then call testFEN() from main().
//
//  Needs these methods on Position (you write them):
//      bool        loadFEN(const std::string& fen);  // false on invalid input
//      std::string toFEN() const;
//      uint8_t     getCastlingRights() const;        // the raw KQkq bits
// ============================================================================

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
const std::string START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE  = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

// Compares two pieces; the color of an empty square is ignored.
bool samePiece(Piece a, Piece b) {
    if (a.type != b.type) return false;
    return a.type == PieceType::NONE || a.color == b.color;
}

// Prints a failure message and returns false, so tests can write: return fail("...");
bool fail(const std::string& name, const std::string& reason) {
    std::cout << "[FAIL] " << name << ": " << reason << "\n";
    return false;
}

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

void testFEN() {
    // 1. The start FEN must give exactly the same position as reset()
    runIsolated("FEN: start position equals reset()", [] {
        const std::string name = "FEN: start position equals reset()";
        Position expected;            // constructor calls reset()
        Position actual;
        actual.clearBoard();
        if (!actual.loadFEN(START_FEN)) return fail(name, "loadFEN returned false");
        for (uint8_t i = 0; i < 64; i++) {
            if (!samePiece(expected.getBoard().retrievePiece(SquareIndex{i}),
                           actual.getBoard().retrievePiece(SquareIndex{i}))) {
                actual.getBoard().printBoard();
                return fail(name, "wrong piece on " + squareToString(SquareIndex{i}));
            }
        }
        if (actual.getSideToMove() != Color::WHITE)        return fail(name, "side to move should be white");
        if (actual.getCastlingRights() != 0x0F)            return fail(name, "castling rights should be 0x0F (KQkq)");
        if (actual.getEnPassantSquare().square != NO_SQUARE.square)
                                                           return fail(name, "en passant square should be NO_SQUARE");
        if (actual.getHalfMoveCount() != 0)                return fail(name, "halfmove clock should be 0");
        if (actual.getFullMoveCount() != 1)                return fail(name, "fullmove number should be 1");
        return pass(name);
    });

    // 2. Side to move, en passant square and a moved pawn after 1. e4
    runIsolated("FEN: after 1. e4 (black to move, en passant e3)", [] {
        const std::string name = "FEN: after 1. e4 (black to move, en passant e3)";
        Position p;
        if (!p.loadFEN("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"))
            return fail(name, "loadFEN returned false");
        if (p.getSideToMove() != Color::BLACK)                  return fail(name, "side to move should be black");
        if (p.getEnPassantSquare().square != sq("e3").square)   return fail(name, "en passant square should be e3, got "
                                                                    + squareToString(p.getEnPassantSquare()));
        if (!samePiece(p.getBoard().retrievePiece(sq("e4")), charToPiece('P'))) return fail(name, "white pawn missing on e4");
        if (p.getBoard().is_occupied(sq("e2")))                 return fail(name, "e2 should be empty");
        return pass(name);
    });

    // 3. Loading must remove the pieces that were on the board before
    runIsolated("FEN: loading replaces the old board completely", [] {
        const std::string name = "FEN: loading replaces the old board completely";
        Position p;                   // starts with all 32 pieces
        if (!p.loadFEN("4k3/8/8/8/8/8/8/4K3 w - - 0 1")) return fail(name, "loadFEN returned false");
        int count = 0;
        for (uint8_t i = 0; i < 64; i++) {
            if (p.getBoard().is_occupied(SquareIndex{i})) count++;
        }
        if (count != 2) {
            p.getBoard().printBoard();
            return fail(name, "expected 2 pieces, found " + std::to_string(count));
        }
        return pass(name);
    });

    // 4. Kiwipete: a busy position with every piece type
    runIsolated("FEN: Kiwipete pieces", [] {
        const std::string name = "FEN: Kiwipete pieces";
        Position p;
        if (!p.loadFEN(KIWIPETE)) return fail(name, "loadFEN returned false");
        struct { const char* square; char piece; } expected[] = {
            {"a8", 'r'}, {"e8", 'k'}, {"h8", 'r'}, {"e7", 'q'}, {"g7", 'b'},
            {"a6", 'b'}, {"b6", 'n'}, {"f6", 'n'}, {"d5", 'P'}, {"e5", 'N'},
            {"b4", 'p'}, {"e4", 'P'}, {"c3", 'N'}, {"f3", 'Q'}, {"h3", 'p'},
            {"d2", 'B'}, {"e2", 'B'}, {"a1", 'R'}, {"e1", 'K'}, {"h1", 'R'},
        };
        for (const auto& e : expected) {
            if (!samePiece(p.getBoard().retrievePiece(sq(e.square)), charToPiece(e.piece))) {
                p.getBoard().printBoard();
                return fail(name, std::string("expected '") + e.piece + "' on " + e.square);
            }
        }
        for (const char* empty : {"b8", "c8", "d8", "f8", "g8", "h7", "b1", "c1", "d1", "f1", "g1"}) {
            if (p.getBoard().is_occupied(sq(empty))) return fail(name, std::string(empty) + " should be empty");
        }
        return pass(name);
    });

    // 5. Castling rights: each letter sets its own bit
    struct CastlingCase { const char* field; uint8_t bits; };
    for (CastlingCase c : { CastlingCase{"KQkq", 0x0F}, CastlingCase{"-", 0x00}, CastlingCase{"K", 0x01},
                            CastlingCase{"Q", 0x02}, CastlingCase{"k", 0x04}, CastlingCase{"q", 0x08},
                            CastlingCase{"Kq", 0x09}, CastlingCase{"Qk", 0x06} }) {
        std::string name = std::string("FEN: castling field \"") + c.field + "\"";
        runIsolated(name, [&] {
            Position p;
            if (!p.loadFEN(std::string("r3k2r/8/8/8/8/8/8/R3K2R w ") + c.field + " - 0 1"))
                return fail(name, "loadFEN returned false");
            if (p.getCastlingRights() != c.bits)
                return fail(name, "expected bits " + std::to_string(c.bits) + ", got "
                                  + std::to_string(p.getCastlingRights()));
            return pass(name);
        });
    }

    // 6. Move counters with more than one digit
    runIsolated("FEN: move counters 37 and 112", [] {
        const std::string name = "FEN: move counters 37 and 112";
        Position p;
        if (!p.loadFEN("8/8/4k3/8/8/4K3/8/8 w - - 37 112")) return fail(name, "loadFEN returned false");
        if (p.getHalfMoveCount() != 37)  return fail(name, "halfmove clock should be 37");
        if (p.getFullMoveCount() != 112) return fail(name, "fullmove number should be 112");
        return pass(name);
    });

    // 7. Invalid FEN strings must be rejected (return false), not crash
    for (const char* bad : {
            "",                                                            // empty
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP w KQkq - 0 1",             // only 7 ranks
            "rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",    // 9 squares in a rank
            "rnbqkbnr/ppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",     // 7 squares in a rank
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNX w KQkq - 0 1",    // unknown piece letter
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1",    // bad side to move
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQxq - 0 1",    // bad castling letter
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq z9 0 1",   // bad en passant square
         }) {
        std::string name = std::string("FEN: rejects \"") + bad + "\"";
        runIsolated(name, [&] {
            Position p;
            if (p.loadFEN(bad)) return fail(name, "loadFEN returned true for an invalid FEN");
            return pass(name);
        });
    }

    // 8. Round trip: loadFEN followed by toFEN must give back the same string
    for (const std::string& fen : {
            START_FEN,
            KIWIPETE,
            std::string("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"),
            std::string("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"),
            std::string("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"),
            std::string("8/8/4k3/8/8/4K3/8/8 b - - 37 112"),
         }) {
        std::string name = "FEN: round trip " + fen;
        runIsolated(name, [&] {
            Position p;
            if (!p.loadFEN(fen)) return fail(name, "loadFEN returned false");
            std::string out = p.toFEN();
            if (out != fen) return fail(name, "toFEN gave \"" + out + "\"");
            return pass(name);
        });
    }
}