// ============================================================================
//  Move generator tests
// ============================================================================

#include "test_helpers.hpp"

// ---------------------------------------------------------------------------
//  Tests
// ---------------------------------------------------------------------------

void testStartingPosition() {
    Position white;   // the constructor sets up the starting position
    check("start position, white: 20 moves", white, {
        "a2a3", "a2a4", "b2b3", "b2b4", "c2c3", "c2c4", "d2d3", "d2d4",
        "e2e3", "e2e4", "f2f3", "f2f4", "g2g3", "g2g4", "h2h3", "h2h4",
        "b1a3", "b1c3", "g1f3", "g1h3"
    });

    Position black;
    black.setSideToMove(Color::BLACK);
    check("start position, black: 20 moves", black, {
        "a7a6", "a7a5", "b7b6", "b7b5", "c7c6", "c7c5", "d7d6", "d7d5",
        "e7e6", "e7e5", "f7f6", "f7f5", "g7g6", "g7g5", "h7h6", "h7h5",
        "b8a6", "b8c6", "g8f6", "g8h6"
    });
}

void testKnight() {
    check("knight d4 alone: 8 moves",
          makePosition({ {'N', "d4"} }, Color::WHITE),
          { "d4b3", "d4b5", "d4c2", "d4c6", "d4e2", "d4e6", "d4f3", "d4f5" });

    check("knight h1 (corner, wrap test)",
          makePosition({ {'N', "h1"} }, Color::WHITE),
          { "h1f2", "h1g3" });

    check("knight a8 (other corner)",
          makePosition({ {'N', "a8"} }, Color::WHITE),
          { "a8b6", "a8c7" });

    check("knight d4: own pawn e6 blocks, enemy f5 can be captured",
          makePosition({ {'N', "d4"}, {'P', "e6"}, {'p', "f5"} }, Color::WHITE),
          { "d4b3", "d4b5", "d4c2", "d4c6", "d4e2", "d4f3", "d4f5" },
          "d4");

    check("black knight g8 alone (black to move)",
          makePosition({ {'n', "g8"} }, Color::BLACK),
          { "g8e7", "g8f6", "g8h6" });
}

void testKing() {
    check("king e4 alone: 8 moves",
          makePosition({ {'K', "e4"} }, Color::WHITE),
          { "e4d3", "e4d4", "e4d5", "e4e3", "e4e5", "e4f3", "e4f4", "e4f5" });

    check("king a1 (corner, edge test)",
          makePosition({ {'K', "a1"} }, Color::WHITE),
          { "a1a2", "a1b1", "a1b2" });

    check("black king h8 (corner, black to move)",
          makePosition({ {'k', "h8"} }, Color::BLACK),
          { "h8g8", "h8g7", "h8h7" });
}

void testPawn() {
    check("white pawn e2 alone: single + double push",
          makePosition({ {'P', "e2"} }, Color::WHITE),
          { "e2e3", "e2e4" });

    checkFlag("e2e4 has the DOUBLE_PAWN_PUSH flag",
              makePosition({ {'P', "e2"} }, Color::WHITE),
              "e2e4", MoveFlags::DOUBLE_PAWN_PUSH);

    check("white pawn e3 (not on start rank): single push only",
          makePosition({ {'P', "e3"} }, Color::WHITE),
          { "e3e4" });

    check("white pawn e2 blocked on e3: no moves",
          makePosition({ {'P', "e2"}, {'p', "e3"} }, Color::WHITE),
          { }, "e2");

    check("white pawn e2, e4 blocked: only e3",
          makePosition({ {'P', "e2"}, {'p', "e4"} }, Color::WHITE),
          { "e2e3" }, "e2");

    check("white pawn e4 captures d5 and f5",
          makePosition({ {'P', "e4"}, {'p', "d5"}, {'p', "f5"} }, Color::WHITE),
          { "e4e5", "e4d5", "e4f5" }, "e4");

    check("white pawn e4: no capture onto own pieces",
          makePosition({ {'P', "e4"}, {'N', "d5"}, {'N', "f5"} }, Color::WHITE),
          { "e4e5" }, "e4");

    check("white pawn a4: capture b5, no wrap to the h-file",
          makePosition({ {'P', "a4"}, {'p', "b5"}, {'p', "h4"} }, Color::WHITE),
          { "a4a5", "a4b5" }, "a4");

    check("white pawn h4: capture g5, no wrap to the a-file",
          makePosition({ {'P', "h4"}, {'p', "g5"}, {'p', "a6"} }, Color::WHITE),
          { "h4h5", "h4g5" }, "h4");

    check("white pawn e7 promotes: 4 moves",
          makePosition({ {'P', "e7"} }, Color::WHITE),
          { "e7e8q", "e7e8r", "e7e8b", "e7e8n" });

    check("white pawn e7: push blocked, capture-promotion on d8",
          makePosition({ {'P', "e7"}, {'k', "e8"}, {'r', "d8"} }, Color::WHITE),
          { "e7d8q", "e7d8r", "e7d8b", "e7d8n" }, "e7");

    check("black pawn e7 alone: single + double push, no captures onto empty squares",
          makePosition({ {'p', "e7"} }, Color::BLACK),
          { "e7e6", "e7e5" });

    check("black pawn d5 captures c4 and e4",
          makePosition({ {'p', "d5"}, {'P', "c4"}, {'P', "e4"} }, Color::BLACK),
          { "d5d4", "d5c4", "d5e4" }, "d5");

    check("black pawn d2 promotes: 4 moves",
          makePosition({ {'p', "d2"} }, Color::BLACK),
          { "d2d1q", "d2d1r", "d2d1b", "d2d1n" });
}

void testSideToMove() {
    check("only the side to move generates moves",
          makePosition({ {'N', "b1"}, {'n', "g8"} }, Color::WHITE),
          { "b1a3", "b1c3", "b1d2" });
}

void testSliders() {
    check("rook a1 alone: 14 moves",
          makePosition({ {'R', "a1"} }, Color::WHITE),
          { "a1a2", "a1a3", "a1a4", "a1a5", "a1a6", "a1a7", "a1a8",
            "a1b1", "a1c1", "a1d1", "a1e1", "a1f1", "a1g1", "a1h1" });

    check("rook d4: own pawn d6 blocks, enemy f4 captured",
          makePosition({ {'R', "d4"}, {'P', "d6"}, {'p', "f4"} }, Color::WHITE),
          { "d4d5", "d4d3", "d4d2", "d4d1", "d4e4", "d4f4", "d4c4", "d4b4", "d4a4" },
          "d4");

    check("bishop c1 alone: 7 moves",
          makePosition({ {'B', "c1"} }, Color::WHITE),
          { "c1b2", "c1a3", "c1d2", "c1e3", "c1f4", "c1g5", "c1h6" });

    check("bishop d4 alone: 13 moves",
          makePosition({ {'B', "d4"} }, Color::WHITE),
          { "d4c3", "d4b2", "d4a1", "d4e5", "d4f6", "d4g7", "d4h8",
            "d4c5", "d4b6", "d4a7", "d4e3", "d4f2", "d4g1" });

    check("queen d4 alone: 27 moves",
          makePosition({ {'Q', "d4"} }, Color::WHITE),
          { "d4d5", "d4d6", "d4d7", "d4d8", "d4d3", "d4d2", "d4d1",
            "d4e4", "d4f4", "d4g4", "d4h4", "d4c4", "d4b4", "d4a4",
            "d4c3", "d4b2", "d4a1", "d4e5", "d4f6", "d4g7", "d4h8",
            "d4c5", "d4b6", "d4a7", "d4e3", "d4f2", "d4g1" });

    check("black rook a8 alone (black to move): 14 moves",
          makePosition({ {'r', "a8"} }, Color::BLACK),
          { "a8a7", "a8a6", "a8a5", "a8a4", "a8a3", "a8a2", "a8a1",
            "a8b8", "a8c8", "a8d8", "a8e8", "a8f8", "a8g8", "a8h8" });
}

void runMoveGenTests() {
    testStartingPosition();
    testKnight();
    testKing();
    testPawn();
    testSideToMove();
    testSliders();
}