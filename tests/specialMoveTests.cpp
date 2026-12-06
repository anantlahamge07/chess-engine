// ============================================================================
//  Special move tests: castling and en passant
//
//  Positions are loaded with Position::fen(). Most checks use the "onlyFrom"
//  argument of check(), so only the moves of the king (castling) or of the
//  pawn under test (en passant) are compared.
//
//  Castling here is pseudo-legal: only rights + empty squares are checked.
//  "Not out of / through / into check" comes with the legal move filter.
// ============================================================================

#include "test_helpers.hpp"

// Loads a FEN; prints a warning if fen() rejects it (the test will then fail).
Position fromFen(const std::string& fen) {
    Position position;
    if (!position.fen(fen)) {
        std::cout << "[WARN] fen() rejected \"" << fen << "\"\n";
    }
    return position;
}

// ---------------------------------------------------------------------------
//  Castling
// ---------------------------------------------------------------------------

void testCastling() {
    // King e1 with both rooks; normal king moves: d1, d2, e2, f2, f1
    check("castling: white KQkq -> both sides",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1g1", "e1c1" }, "e1");

    check("castling: black KQkq -> both sides",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"),
          { "e8d8", "e8d7", "e8e7", "e8f7", "e8f8", "e8g8", "e8c8" }, "e8");

    check("castling: rights '-' -> no castling",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1" }, "e1");

    check("castling: only 'K' -> only e1g1",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R w K - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1g1" }, "e1");

    check("castling: only 'Q' -> only e1c1",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R w Q - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1c1" }, "e1");

    check("castling: only 'q', black to move -> only e8c8",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R b q - 0 1"),
          { "e8d8", "e8d7", "e8e7", "e8f7", "e8f8", "e8c8" }, "e8");

    check("castling: black rights don't count for white ('kq', white to move)",
          fromFen("r3k2r/8/8/8/8/8/8/R3K2R w kq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1" }, "e1");

    // b1 is not crossed by the king, but the rook passes it -> must be empty
    check("castling: own knight on b1 blocks queenside only",
          fromFen("r3k2r/8/8/8/8/8/8/RN2K2R w KQkq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1g1" }, "e1");

    check("castling: own bishop on c1 blocks queenside",
          fromFen("r3k2r/8/8/8/8/8/8/R1B1K2R w KQkq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1g1" }, "e1");

    // Enemy piece on f1: king may capture it, but kingside castling is blocked
    check("castling: enemy bishop on f1 blocks kingside",
          fromFen("r3k2r/8/8/8/8/8/8/R3Kb1R w KQkq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1c1" }, "e1");

    check("castling: own knight on g1 blocks kingside",
          fromFen("r3k2r/8/8/8/8/8/8/R3K1NR w KQkq - 0 1"),
          { "e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1c1" }, "e1");

    check("castling: black knight on b8 blocks black queenside",
          fromFen("rn2k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"),
          { "e8d8", "e8d7", "e8e7", "e8f7", "e8f8", "e8g8" }, "e8");

    check("castling: black knight on g8 blocks black kingside",
          fromFen("r3k1nr/8/8/8/8/8/8/R3K2R b KQkq - 0 1"),
          { "e8d8", "e8d7", "e8e7", "e8f7", "e8f8", "e8c8" }, "e8");

    check("castling: none from the start position (pieces in the way)",
          Position{}, {}, "e1");

    checkFlag("castling: e1g1 has the CASTLE flag",
              fromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"), "e1g1", MoveFlags::CASTLE);
    checkFlag("castling: e1c1 has the CASTLE flag",
              fromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"), "e1c1", MoveFlags::CASTLE);
    checkFlag("castling: e8g8 has the CASTLE flag",
              fromFen("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"), "e8g8", MoveFlags::CASTLE);
    checkFlag("castling: e8c8 has the CASTLE flag",
              fromFen("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"), "e8c8", MoveFlags::CASTLE);
}

// ---------------------------------------------------------------------------
//  En passant
// ---------------------------------------------------------------------------

void testEnPassant() {
    // After 1. e4 ... 2. e5 d5: white pawn e5 can take d6 en passant
    check("en passant: white e5 takes d6",
          fromFen("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3"),
          { "e5e6", "e5d6" }, "e5");

    checkFlag("en passant: e5d6 has the EN_PASSANT flag",
              fromFen("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3"),
              "e5d6", MoveFlags::EN_PASSANT);

    // Two white pawns next to the double-pushed black pawn
    check("en passant: pawn d5 (left of e5) can take e6",
          fromFen("4k3/8/8/3PpP2/8/8/8/4K3 w - e6 0 1"),
          { "d5d6", "d5e6" }, "d5");

    check("en passant: pawn f5 (right of e5) can take e6",
          fromFen("4k3/8/8/3PpP2/8/8/8/4K3 w - e6 0 1"),
          { "f5f6", "f5e6" }, "f5");

    // Black side: after 1. e4, black pawn d4 takes e3
    check("en passant: black d4 takes e3",
          fromFen("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1"),
          { "d4d3", "d4e3" }, "d4");

    checkFlag("en passant: d4e3 has the EN_PASSANT flag",
              fromFen("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1"),
              "d4e3", MoveFlags::EN_PASSANT);

    check("en passant: black f4 takes e3 (from the other side)",
          fromFen("4k3/8/8/8/4Pp2/8/8/4K3 b - e3 0 1"),
          { "f4f3", "f4e3" }, "f4");

    // Edge files
    check("en passant: a-file pawn a5 takes b6",
          fromFen("4k3/8/8/Pp6/8/8/8/4K3 w - b6 0 1"),
          { "a5a6", "a5b6" }, "a5");

    check("en passant: h-file pawn h5 takes g6",
          fromFen("4k3/8/8/6pP/8/8/8/4K3 w - g6 0 1"),
          { "h5h6", "h5g6" }, "h5");

    // Wrap test: pawn on h5, en passant square a6 -> must NOT wrap around the board
    check("en passant: pawn h5 does not wrap to a6",
          fromFen("4k3/8/8/p6P/8/8/8/4K3 w - a6 0 1"),
          { "h5h6" }, "h5");

    check("en passant: pawn a5 does not wrap to h6",
          fromFen("4k3/8/8/P6p/8/8/8/4K3 w - h6 0 1"),
          { "a5a6" }, "a5");

    // En passant square exists but no pawn attacks it
    check("en passant: square d6 not reachable from e2",
          fromFen("4k3/8/8/3p4/8/8/4P3/4K3 w - d6 0 1"),
          { "e2e3", "e2e4" }, "e2");

    check("en passant: pawn two files away (b5) can't take d6",
          fromFen("4k3/8/8/1P1p4/8/8/8/4K3 w - d6 0 1"),
          { "b5b6" }, "b5");

    // Without an en passant square there is no en passant capture
    check("en passant: no capture without an en passant square",
          fromFen("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 3"),
          { "e5e6" }, "e5");

    // Only the side to move: black pawn next to the en passant square, white to move
    check("en passant: black pawn doesn't capture when white is to move",
          fromFen("4k3/8/8/8/3pP3/8/8/4K3 w - - 0 1"),
          {}, "d4");
}

void runSpecialMoveTests() {
    testCastling();
    testEnPassant();
}