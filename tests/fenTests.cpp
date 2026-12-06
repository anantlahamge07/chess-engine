// ============================================================================
//  FEN tests
//
//  Tests Position::fen(const std::string&), which should:
//    - return true and set up the whole position for a valid FEN
//    - return false for an invalid FEN and leave the position unchanged
//
//  The castling tests need  uint8_t getCastlingRights() const;
//  (reported as [SKIP] until it exists).
// ============================================================================

#include "test_helpers.hpp"

// If you rename Position::fen, change it here only.
inline bool loadFen(Position& position, const std::string& fen) {
    return position.fen(fen);
}

const std::string START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE  = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

// ---------------------------------------------------------------------------
//  Helpers
// ---------------------------------------------------------------------------

// Compares two pieces; the color of an empty square is ignored.
bool samePiece(Piece a, Piece b) {
    if (a.type != b.type) return false;
    return a.type == PieceType::NONE || a.color == b.color;
}

bool fail(const std::string& name, const std::string& reason) {
    std::cout << "[FAIL] " << name << ": " << reason << "\n";
    return false;
}

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

void skip(const std::string& name, const std::string& reason) {
    std::cout << "[SKIP] " << name << " (" << reason << ")\n";
}

int countPieces(const Position& position) {
    int count = 0;
    for (uint8_t i = 0; i < 64; i++) {
        if (position.getBoard().is_occupied(SquareIndex{i})) count++;
    }
    return count;
}

// Checks that the given squares hold exactly these pieces and that every
// other square is empty. Prints the board on failure.
bool boardIs(const std::string& name, const Position& position,
             std::initializer_list<Placement> pieces) {
    Piece expected[64];
    for (int i = 0; i < 64; i++) expected[i] = EmptyPiece;
    for (const Placement& p : pieces) expected[sq(p.square).square] = charToPiece(p.piece);

    for (uint8_t i = 0; i < 64; i++) {
        Piece actual = position.getBoard().retrievePiece(SquareIndex{i});
        if (!samePiece(actual, expected[i])) {
            position.getBoard().printBoard();
            std::string what = expected[i].type == PieceType::NONE
                ? "should be empty"
                : "has the wrong piece (or wrong color)";
            return fail(name, squareToString(SquareIndex{i}) + " " + what);
        }
    }
    return true;
}

// True if Position has the method; used to skip tests until it exists.
template <typename P>
constexpr bool hasCastlingGetter = requires(const P& p) { p.getCastlingRights(); };

// ---------------------------------------------------------------------------
//  Tests
// ---------------------------------------------------------------------------

void testFenBoard() {
    runIsolated("FEN board: start position equals reset()", [] {
        const std::string name = "FEN board: start position equals reset()";
        Position expected;   // the constructor calls reset()
        Position actual;
        actual.clearBoard();
        if (!loadFen(actual, START_FEN)) return fail(name, "fen() returned false");
        for (uint8_t i = 0; i < 64; i++) {
            if (!samePiece(expected.getBoard().retrievePiece(SquareIndex{i}),
                           actual.getBoard().retrievePiece(SquareIndex{i}))) {
                actual.getBoard().printBoard();
                return fail(name, "wrong piece on " + squareToString(SquareIndex{i}));
            }
        }
        return pass(name);
    });

    runIsolated("FEN board: 4k3/8/8/8/4P3/8/8/4K3 (3 pieces)", [] {
        const std::string name = "FEN board: 4k3/8/8/8/4P3/8/8/4K3 (3 pieces)";
        Position p;
        if (!loadFen(p, "4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1")) return fail(name, "fen() returned false");
        if (!boardIs(name, p, { {'k', "e8"}, {'P', "e4"}, {'K', "e1"} })) return false;
        return pass(name);
    });

    runIsolated("FEN board: every piece letter, both colors", [] {
        const std::string name = "FEN board: every piece letter, both colors";
        Position p;
        if (!loadFen(p, "KQRBNP2/kqrbnp2/8/8/8/8/8/8 w - - 0 1")) return fail(name, "fen() returned false");
        if (!boardIs(name, p, { {'K', "a8"}, {'Q', "b8"}, {'R', "c8"}, {'B', "d8"}, {'N', "e8"}, {'P', "f8"},
                                {'k', "a7"}, {'q', "b7"}, {'r', "c7"}, {'b', "d7"}, {'n', "e7"}, {'p', "f7"} }))
            return false;
        return pass(name);
    });

    runIsolated("FEN board: digits between pieces (1p1p1p1p)", [] {
        const std::string name = "FEN board: digits between pieces (1p1p1p1p)";
        Position p;
        if (!loadFen(p, "8/1p1p1p1p/P1P1P1P1/8/8/8/8/8 w - - 0 1")) return fail(name, "fen() returned false");
        if (!boardIs(name, p, { {'p', "b7"}, {'p', "d7"}, {'p', "f7"}, {'p', "h7"},
                                {'P', "a6"}, {'P', "c6"}, {'P', "e6"}, {'P', "g6"} }))
            return false;
        return pass(name);
    });

    runIsolated("FEN board: pieces in the corners", [] {
        const std::string name = "FEN board: pieces in the corners";
        Position p;
        if (!loadFen(p, "r6k/8/8/8/8/8/8/K6R w - - 0 1")) return fail(name, "fen() returned false");
        if (!boardIs(name, p, { {'r', "a8"}, {'k', "h8"}, {'K', "a1"}, {'R', "h1"} })) return false;
        return pass(name);
    });

    runIsolated("FEN board: loading replaces the old board completely", [] {
        const std::string name = "FEN board: loading replaces the old board completely";
        Position p;   // starts with all 32 pieces
        if (!loadFen(p, "4k3/8/8/8/8/8/8/4K3 w - - 0 1")) return fail(name, "fen() returned false");
        if (countPieces(p) != 2) {
            p.getBoard().printBoard();
            return fail(name, "expected 2 pieces, found " + std::to_string(countPieces(p)));
        }
        return pass(name);
    });

    runIsolated("FEN board: Kiwipete (busy position)", [] {
        const std::string name = "FEN board: Kiwipete (busy position)";
        Position p;
        if (!loadFen(p, KIWIPETE)) return fail(name, "fen() returned false");
        if (!boardIs(name, p, {
                {'r', "a8"}, {'k', "e8"}, {'r', "h8"},
                {'p', "a7"}, {'p', "c7"}, {'p', "d7"}, {'q', "e7"}, {'p', "f7"}, {'b', "g7"},
                {'b', "a6"}, {'n', "b6"}, {'p', "e6"}, {'n', "f6"}, {'p', "g6"},
                {'P', "d5"}, {'N', "e5"},
                {'p', "b4"}, {'P', "e4"},
                {'N', "c3"}, {'Q', "f3"}, {'p', "h3"},
                {'P', "a2"}, {'P', "b2"}, {'P', "c2"}, {'B', "d2"}, {'B', "e2"}, {'P', "f2"}, {'P', "g2"}, {'P', "h2"},
                {'R', "a1"}, {'K', "e1"}, {'R', "h1"} }))
            return false;
        return pass(name);
    });
}

void testFenState() {
    runIsolated("FEN state: start position (white, no en passant, 0 1)", [] {
        const std::string name = "FEN state: start position (white, no en passant, 0 1)";
        Position p;
        p.setSideToMove(Color::BLACK);   // make sure fen() really sets these
        p.setHalfMoveCount(50);
        p.setFullMoveCount(99);
        p.setEnPassantSquare(sq("d6"));
        if (!loadFen(p, START_FEN))                          return fail(name, "fen() returned false");
        if (p.getSideToMove() != Color::WHITE)               return fail(name, "side to move should be white");
        if (p.getEnPassantSquare().square != NO_SQUARE.square)
            return fail(name, "en passant square should be NO_SQUARE, got " + squareToString(p.getEnPassantSquare()));
        if (p.getHalfMoveCount() != 0)                       return fail(name, "halfmove clock should be 0, got "
                                                                 + std::to_string(p.getHalfMoveCount()));
        if (p.getFullMoveCount() != 1)                       return fail(name, "fullmove number should be 1, got "
                                                                 + std::to_string(p.getFullMoveCount()));
        return pass(name);
    });

    runIsolated("FEN state: after 1. e4 (black to move, en passant e3)", [] {
        const std::string name = "FEN state: after 1. e4 (black to move, en passant e3)";
        Position p;
        if (!loadFen(p, "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"))
            return fail(name, "fen() returned false");
        if (p.getSideToMove() != Color::BLACK) return fail(name, "side to move should be black");
        if (p.getEnPassantSquare().square != sq("e3").square)
            return fail(name, "en passant square should be e3, got " + squareToString(p.getEnPassantSquare()));
        return pass(name);
    });

    runIsolated("FEN state: en passant square d6 (white to move)", [] {
        const std::string name = "FEN state: en passant square d6 (white to move)";
        Position p;
        if (!loadFen(p, "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2")) return fail(name, "fen() returned false");
        if (p.getEnPassantSquare().square != sq("d6").square)
            return fail(name, "en passant square should be d6, got " + squareToString(p.getEnPassantSquare()));
        return pass(name);
    });

    runIsolated("FEN state: move counters 37 and 112", [] {
        const std::string name = "FEN state: move counters 37 and 112";
        Position p;
        if (!loadFen(p, "8/8/4k3/8/8/4K3/8/8 w - - 37 112")) return fail(name, "fen() returned false");
        if (p.getHalfMoveCount() != 37)  return fail(name, "halfmove clock should be 37, got "
                                             + std::to_string(p.getHalfMoveCount()));
        if (p.getFullMoveCount() != 112) return fail(name, "fullmove number should be 112, got "
                                             + std::to_string(p.getFullMoveCount()));
        return pass(name);
    });
}

// A template so the castling tests compile even before getCastlingRights() exists.
template <typename P = Position>
void testFenCastling() {
    struct Case { const char* field; uint8_t bits; };
    const Case cases[] = { {"KQkq", 0x0F}, {"-", 0x00}, {"K", 0x01}, {"Q", 0x02},
                           {"k", 0x04}, {"q", 0x08}, {"Kq", 0x09}, {"Qk", 0x06} };
    for (const Case& c : cases) {
        std::string name = std::string("FEN castling: \"") + c.field + "\"";
        if constexpr (hasCastlingGetter<P>) {
            runIsolated(name, [&] {
                P p;
                if (!loadFen(p, std::string("r3k2r/8/8/8/8/8/8/R3K2R w ") + c.field + " - 0 1"))
                    return fail(name, "fen() returned false");
                if (p.getCastlingRights() != c.bits)
                    return fail(name, "expected bits " + std::to_string(c.bits) + ", got "
                                      + std::to_string(p.getCastlingRights()));
                return pass(name);
            });
        } else {
            skip(name, "add getCastlingRights() to Position");
        }
    }
}

void testFenInvalid() {
    struct Case { const char* fen; const char* why; };
    const Case cases[] = {
        { "",                                                            "empty string" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -",        "missing move counters" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP w KQkq - 0 1",             "only 7 ranks" },
        { "rnbqkbnr/pppppppp/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",  "9 ranks" },
        { "rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",    "digit 9" },
        { "rnbqkbnr/pppppppp/0/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",    "digit 0" },
        { "rnbqkbnr/pppppppp/44P/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",  "9 squares in a rank" },
        { "rnbqkbnr/ppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",     "7 squares in a rank" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNX w KQkq - 0 1",    "unknown piece letter X" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1",    "side to move x" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR white KQkq - 0 1","side to move 'white'" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQxq - 0 1",    "castling letter x" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq z9 0 1",   "en passant z9" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e9 0 1",   "en passant e9" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e 0 1",    "en passant 'e' (no rank)" },
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - x 1",    "halfmove clock not a number" },
    };
    for (const Case& c : cases) {
        std::string name = std::string("FEN invalid: ") + c.why;
        runIsolated(name, [&] {
            Position p;
            if (loadFen(p, c.fen)) return fail(name, "fen() returned true for \"" + std::string(c.fen) + "\"");
            return pass(name);
        });
    }

    // After a rejected FEN the position must still be exactly what it was before.
    runIsolated("FEN invalid: position stays unchanged after a rejected FEN", [] {
        const std::string name = "FEN invalid: position stays unchanged after a rejected FEN";
        Position p;   // start position, white to move
        // the board part is valid, the en passant field is not
        if (loadFen(p, "4k3/8/8/8/8/8/8/4K3 b - z9 7 30")) return fail(name, "fen() returned true");
        Position fresh;
        for (uint8_t i = 0; i < 64; i++) {
            if (!samePiece(p.getBoard().retrievePiece(SquareIndex{i}),
                           fresh.getBoard().retrievePiece(SquareIndex{i}))) {
                p.getBoard().printBoard();
                return fail(name, "board was changed (" + squareToString(SquareIndex{i}) + ")");
            }
        }
        if (p.getSideToMove() != Color::WHITE) return fail(name, "side to move was changed");
        if (p.getHalfMoveCount() != 0)         return fail(name, "halfmove clock was changed");
        if (p.getFullMoveCount() != 1)         return fail(name, "fullmove number was changed");
        return pass(name);
    });
}

// Full-position check without toFEN(): the test decodes each FEN on its own
// (a tiny reference decoder below) and compares every square and every field
// with what fen() loaded.
uint8_t expectedCastling(const std::string& field) {
    uint8_t bits = 0;
    for (char c : field) {
        if (c == 'K') bits |= 0x01;
        if (c == 'Q') bits |= 0x02;
        if (c == 'k') bits |= 0x04;
        if (c == 'q') bits |= 0x08;
    }
    return bits;
}

bool positionMatchesFen(const std::string& name, const Position& p, const std::string& fen) {
    std::stringstream ss(fen);
    std::string placement, side, castling, ep;
    int half = 0, full = 0;
    ss >> placement >> side >> castling >> ep >> half >> full;

    // expand the placement field into 64 squares (index = 8 * (rank - 1) + file)
    Piece expected[64];
    for (int i = 0; i < 64; i++) expected[i] = EmptyPiece;
    int rank = 8, file = 0;
    for (char c : placement) {
        if (c == '/')                { rank--; file = 0; }
        else if (c >= '1' && c <= '8') { file += c - '0'; }
        else                         { expected[8 * (rank - 1) + file] = charToPiece(c); file++; }
    }

    for (uint8_t i = 0; i < 64; i++) {
        if (!samePiece(p.getBoard().retrievePiece(SquareIndex{i}), expected[i])) {
            p.getBoard().printBoard();
            return fail(name, "wrong piece on " + squareToString(SquareIndex{i}));
        }
    }
    Color expectedSide = (side == "w") ? Color::WHITE : Color::BLACK;
    if (p.getSideToMove() != expectedSide) return fail(name, "wrong side to move");
    if (p.getCastlingRights() != expectedCastling(castling))
        return fail(name, "castling bits should be " + std::to_string(expectedCastling(castling))
                          + ", got " + std::to_string(p.getCastlingRights()));
    uint8_t expectedEp = (ep == "-") ? NO_SQUARE.square : sq(ep).square;
    if (p.getEnPassantSquare().square != expectedEp)
        return fail(name, "en passant square should be " + ep + ", got "
                          + squareToString(p.getEnPassantSquare()));
    if (p.getHalfMoveCount() != half) return fail(name, "wrong halfmove clock");
    if (p.getFullMoveCount() != static_cast<uint32_t>(full)) return fail(name, "wrong fullmove number");
    return true;
}

void testFenFullPositions() {
    const std::string fens[] = {
        START_FEN,
        KIWIPETE,
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "8/8/4k3/8/8/4K3/8/8 b - - 37 112",
    };
    for (const std::string& fen : fens) {
        std::string name = "FEN full position: " + fen;
        runIsolated(name, [&] {
            Position p;
            if (!loadFen(p, fen)) return fail(name, "fen() returned false");
            if (!positionMatchesFen(name, p, fen)) return false;
            return pass(name);
        });
    }
}

void runFenTests() {
    testFenBoard();
    testFenState();
    testFenCastling();
    testFenInvalid();
    testFenFullPositions();
}