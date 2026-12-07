// ============================================================================
//  makeMove tests
//
//  Every test loads a FEN, plays ONE move, and compares the result with the
//  FEN the position should have afterwards: board, side to move, castling
//  rights, en passant square, halfmove clock and fullmove number.
//  It also checks the returned UndoInfo: the captured piece and the OLD
//  castling rights, en passant square and halfmove clock.
//
//  The moves are built by hand, so these tests don't depend on the move
//  generator. Works whether makeMove returns UndoInfo or optional<UndoInfo>.
//
//  Convention: the en passant square is set after EVERY double pawn push,
//  even if no enemy pawn could capture there.
// ============================================================================

#include "test_helpers.hpp"

#include <optional>

namespace {

// "e2e4" or "e7e8q" plus a flag -> Move
Move toMove(const std::string& text, MoveFlags flag) {
    PieceType promotion = text.size() > 4 ? charToPiece(text[4]).type : PieceType::NONE;
    return Move{ sq(text.substr(0, 2)), sq(text.substr(2, 2)), promotion, flag };
}

std::string pieceName(Piece piece) {
    if (piece.type == PieceType::NONE) return "nothing";
    std::string color = piece.color == Color::WHITE ? "white " : "black ";
    switch (piece.type) {
        case PieceType::PAWN:   return color + "pawn";
        case PieceType::KNIGHT: return color + "knight";
        case PieceType::BISHOP: return color + "bishop";
        case PieceType::ROOK:   return color + "rook";
        case PieceType::QUEEN:  return color + "queen";
        case PieceType::KING:   return color + "king";
        default:                return color + "(invalid piece)";
    }
}

std::string castlingName(uint8_t rights) {
    std::string result;
    if (rights & 0x01) result += 'K';
    if (rights & 0x02) result += 'Q';
    if (rights & 0x04) result += 'k';
    if (rights & 0x08) result += 'q';
    return result.empty() ? "-" : result;
}

std::string enPassantName(SquareIndex square) {
    return square.square == NO_SQUARE.square ? "-" : squareToString(square);
}

std::string colorName(Color color) {
    return color == Color::WHITE ? "white" : "black";
}

// Adds a line to problems if the two values differ.
void compare(std::vector<std::string>& problems, const std::string& what,
             const std::string& expected, const std::string& actual) {
    if (expected != actual) {
        problems.push_back(what + ": expected " + expected + ", got " + actual);
    }
}

void comparePositions(std::vector<std::string>& problems,
                      const Position& expected, const Position& actual) {
    for (uint8_t i = 0; i < 64; i++) {
        SquareIndex square{i};
        compare(problems, squareToString(square),
                pieceName(expected.getBoard().retrievePiece(square)),
                pieceName(actual.getBoard().retrievePiece(square)));
    }
    compare(problems, "side to move",
            colorName(expected.getSideToMove()), colorName(actual.getSideToMove()));
    compare(problems, "castling rights",
            castlingName(expected.getCastlingRights()), castlingName(actual.getCastlingRights()));
    compare(problems, "en passant square",
            enPassantName(expected.getEnPassantSquare()), enPassantName(actual.getEnPassantSquare()));
    compare(problems, "halfmove clock",
            std::to_string(expected.getHalfMoveCount()), std::to_string(actual.getHalfMoveCount()));
    compare(problems, "fullmove number",
            std::to_string(expected.getFullMoveCount()), std::to_string(actual.getFullMoveCount()));
}

bool report(const std::string& name, const std::vector<std::string>& problems) {
    if (problems.empty()) {
        std::cout << "[PASS] " << name << "\n";
        return true;
    }
    std::cout << "[FAIL] " << name << "\n";
    for (const std::string& problem : problems) std::cout << "       " << problem << "\n";
    return false;
}

// Plays one move and checks the new position and the UndoInfo.
// captured: FEN letter of the captured piece, '.' if nothing is captured.
void checkMove(const std::string& name, const std::string& before, const std::string& move,
               MoveFlags flag, const std::string& after, char captured = '.') {
    runIsolated(name, [&]() -> bool {
        Position position, old, expected;
        if (!position.fen(before) || !old.fen(before) || !expected.fen(after)) {
            return report(name, { "fen() rejected a test position" });
        }

        std::optional<UndoInfo> undo = position.makeMove(toMove(move, flag));
        if (!undo.has_value()) {
            return report(name, { "makeMove returned nullopt for a valid move" });
        }

        std::vector<std::string> problems;
        comparePositions(problems, expected, position);
        compare(problems, "UndoInfo captured piece",
                pieceName(charToPiece(captured)), pieceName(undo->piece));
        compare(problems, "UndoInfo old castling rights",
                castlingName(old.getCastlingRights()), castlingName(undo->castlingRights));
        compare(problems, "UndoInfo old en passant square",
                enPassantName(old.getEnPassantSquare()), enPassantName(undo->enPassantSquare));
        compare(problems, "UndoInfo old halfmove clock",
                std::to_string(old.getHalfMoveCount()), std::to_string(undo->halfMoveCount));
        return report(name, problems);
    });
}

// ---------------------------------------------------------------------------
//  Normal moves, captures and counters
// ---------------------------------------------------------------------------

void testNormalMoves() {
    checkMove("normal: white knight g1f3 (halfmove +1, fullmove stays)",
              "4k3/8/8/8/8/8/8/4K1N1 w - - 3 7", "g1f3", MoveFlags::NONE,
              "4k3/8/8/8/8/5N2/8/4K3 b - - 4 7");

    checkMove("normal: black knight g8f6 (halfmove +1, fullmove +1)",
              "4k1n1/8/8/8/8/8/8/4K3 b - - 3 7", "g8f6", MoveFlags::NONE,
              "4k3/8/5n2/8/8/8/8/4K3 w - - 4 8");

    checkMove("normal: white single pawn push resets the halfmove clock",
              "4k3/8/8/8/8/8/4P3/4K3 w - - 9 20", "e2e3", MoveFlags::NONE,
              "4k3/8/8/8/8/4P3/8/4K3 b - - 0 20");

    checkMove("normal: black single pawn push resets the halfmove clock",
              "4k3/4p3/8/8/8/8/8/4K3 b - - 9 20", "e7e6", MoveFlags::NONE,
              "4k3/8/4p3/8/8/8/8/4K3 w - - 0 21");

    checkMove("capture: white rook takes knight",
              "4k3/8/8/3n4/8/8/8/3RK3 w - - 5 10", "d1d5", MoveFlags::NONE,
              "4k3/8/8/3R4/8/8/8/4K3 b - - 0 10", 'n');

    checkMove("capture: black bishop takes queen",
              "4k3/8/8/8/3b4/8/5Q2/4K3 b - - 5 10", "d4f2", MoveFlags::NONE,
              "4k3/8/8/8/8/8/5b2/4K3 w - - 0 11", 'Q');

    checkMove("capture: pawn takes pawn",
              "4k3/8/8/3p4/4P3/8/8/4K3 w - - 2 10", "e4d5", MoveFlags::NONE,
              "4k3/8/8/3P4/8/8/8/4K3 b - - 0 10", 'p');
}

// ---------------------------------------------------------------------------
//  Double pawn push
// ---------------------------------------------------------------------------

void testDoublePush() {
    checkMove("double push: e2e4 from the start position sets e3",
              "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
              "e2e4", MoveFlags::DOUBLE_PAWN_PUSH,
              "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");

    checkMove("double push: black d7d5 replaces the old square e3 with d6",
              "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
              "d7d5", MoveFlags::DOUBLE_PAWN_PUSH,
              "rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 2");

    checkMove("double push: resets the halfmove clock",
              "4k3/8/8/8/8/8/P7/4K3 w - - 12 30", "a2a4", MoveFlags::DOUBLE_PAWN_PUSH,
              "4k3/8/8/8/P7/8/8/4K3 b - a3 0 30");

    checkMove("en passant square is cleared by a normal move",
              "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
              "g8f6", MoveFlags::NONE,
              "rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 1 2");
}

// ---------------------------------------------------------------------------
//  En passant
// ---------------------------------------------------------------------------

void testEnPassantMoves() {
    checkMove("en passant: white captures to the left (e5d6)",
              "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 3", "e5d6", MoveFlags::EN_PASSANT,
              "4k3/8/3P4/8/8/8/8/4K3 b - - 0 3", 'p');

    checkMove("en passant: white captures to the right (e5f6)",
              "4k3/8/8/4Pp2/8/8/8/4K3 w - f6 0 3", "e5f6", MoveFlags::EN_PASSANT,
              "4k3/8/5P2/8/8/8/8/4K3 b - - 0 3", 'p');

    checkMove("en passant: black captures to the right (d4e3)",
              "4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 3", "d4e3", MoveFlags::EN_PASSANT,
              "4k3/8/8/8/8/4p3/8/4K3 w - - 0 4", 'P');

    checkMove("en passant: black captures to the left (d4c3)",
              "4k3/8/8/8/2Pp4/8/8/4K3 b - c3 0 3", "d4c3", MoveFlags::EN_PASSANT,
              "4k3/8/8/8/8/2p5/8/4K3 w - - 0 4", 'P');
}

// ---------------------------------------------------------------------------
//  Promotion
// ---------------------------------------------------------------------------

void testPromotion() {
    checkMove("promotion: white a7a8 to queen",
              "4k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7a8q", MoveFlags::PROMOTION,
              "Q3k3/8/8/8/8/8/8/4K3 b - - 0 40");

    checkMove("promotion: white a7a8 to rook",
              "4k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7a8r", MoveFlags::PROMOTION,
              "R3k3/8/8/8/8/8/8/4K3 b - - 0 40");

    checkMove("promotion: white a7a8 to bishop",
              "4k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7a8b", MoveFlags::PROMOTION,
              "B3k3/8/8/8/8/8/8/4K3 b - - 0 40");

    checkMove("promotion: black h2h1 to knight",
              "4k3/8/8/8/8/8/7p/4K3 b - - 4 40", "h2h1n", MoveFlags::PROMOTION,
              "4k3/8/8/8/8/8/8/4K2n w - - 0 41");

    checkMove("promotion: white captures on b8",
              "1r2k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7b8q", MoveFlags::PROMOTION,
              "1Q2k3/8/8/8/8/8/8/4K3 b - - 0 40", 'r');

    checkMove("promotion: capturing the rook on h8 removes black's kingside right",
              "r3k2r/6P1/8/8/8/8/8/4K3 w kq - 4 40", "g7h8q", MoveFlags::PROMOTION,
              "r3k2Q/8/8/8/8/8/8/4K3 b q - 0 40", 'r');
}

// ---------------------------------------------------------------------------
//  Castling
// ---------------------------------------------------------------------------

const std::string CASTLE_WHITE = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 5 10";
const std::string CASTLE_BLACK = "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 5 10";

void testCastlingMoves() {
    checkMove("castling: white kingside (rook h1 -> f1)",
              CASTLE_WHITE, "e1g1", MoveFlags::CASTLE,
              "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 6 10");

    checkMove("castling: white queenside (rook a1 -> d1)",
              CASTLE_WHITE, "e1c1", MoveFlags::CASTLE,
              "r3k2r/8/8/8/8/8/8/2KR3R b kq - 6 10");

    checkMove("castling: black kingside (rook h8 -> f8)",
              CASTLE_BLACK, "e8g8", MoveFlags::CASTLE,
              "r4rk1/8/8/8/8/8/8/R3K2R w KQ - 6 11");

    checkMove("castling: black queenside (rook a8 -> d8)",
              CASTLE_BLACK, "e8c8", MoveFlags::CASTLE,
              "2kr3r/8/8/8/8/8/8/R3K2R w KQ - 6 11");
}

// ---------------------------------------------------------------------------
//  Castling rights
// ---------------------------------------------------------------------------

void testCastlingRights() {
    checkMove("rights: white king move loses K and Q",
              CASTLE_WHITE, "e1e2", MoveFlags::NONE,
              "r3k2r/8/8/8/8/8/4K3/R6R b kq - 6 10");

    checkMove("rights: black king move loses k and q",
              CASTLE_BLACK, "e8e7", MoveFlags::NONE,
              "r6r/4k3/8/8/8/8/8/R3K2R w KQ - 6 11");

    checkMove("rights: rook leaves a1, loses only Q",
              CASTLE_WHITE, "a1b1", MoveFlags::NONE,
              "r3k2r/8/8/8/8/8/8/1R2K2R b Kkq - 6 10");

    checkMove("rights: rook leaves h1, loses only K",
              CASTLE_WHITE, "h1g1", MoveFlags::NONE,
              "r3k2r/8/8/8/8/8/8/R3K1R1 b Qkq - 6 10");

    checkMove("rights: rook leaves a8, loses only q",
              CASTLE_BLACK, "a8b8", MoveFlags::NONE,
              "1r2k2r/8/8/8/8/8/8/R3K2R w KQk - 6 11");

    checkMove("rights: rook leaves h8, loses only k",
              CASTLE_BLACK, "h8g8", MoveFlags::NONE,
              "r3k1r1/8/8/8/8/8/8/R3K2R w KQq - 6 11");

    // The rook moves away AND captures a rook in its corner: both sides lose one
    checkMove("rights: a1 takes a8, loses Q and q",
              CASTLE_WHITE, "a1a8", MoveFlags::NONE,
              "R3k2r/8/8/8/8/8/8/4K2R b Kk - 0 10", 'r');

    checkMove("rights: h8 takes h1, loses K and k",
              CASTLE_BLACK, "h8h1", MoveFlags::NONE,
              "r3k3/8/8/8/8/8/8/R3K2r w Qq - 0 11", 'R');

    // Here only the captured rook's side loses a right
    checkMove("rights: bishop takes the rook on h8, black loses only k",
              "r3k2r/8/8/8/8/8/1B6/R3K2R w KQkq - 5 10", "b2h8", MoveFlags::NONE,
              "r3k2B/8/8/8/8/8/8/R3K2R b KQq - 0 10", 'r');

    checkMove("rights: bishop takes the rook on a1, white loses only Q",
              "r3k2r/6b1/8/8/8/8/8/R3K2R b KQkq - 5 10", "g7a1", MoveFlags::NONE,
              "r3k2r/8/8/8/8/8/8/b3K2R w Kkq - 0 11", 'R');

    checkMove("rights: an unrelated move keeps all of them",
              "r3k2r/8/8/8/8/8/1B6/R3K2R w KQkq - 5 10", "b2c3", MoveFlags::NONE,
              "r3k2r/8/8/8/8/2B5/8/R3K2R b KQkq - 6 10");

    // A right that is already gone must not come back (e.g. by using XOR)
    checkMove("rights: rook leaves a1 when Q is already gone",
              "r3k2r/8/8/8/8/8/8/R3K2R w Kkq - 5 10", "a1b1", MoveFlags::NONE,
              "r3k2r/8/8/8/8/8/8/1R2K2R b Kkq - 6 10");
}

// ---------------------------------------------------------------------------
//  Several moves in a row
// ---------------------------------------------------------------------------

void testMoveSequence() {
    const std::string name = "sequence: 1.e4 e5 2.Nf3 Nc6 3.Bb5 a6 4.Bxc6 dxc6 5.O-O";
    runIsolated(name, [&]() -> bool {
        Position position, expected;
        position.makeMove(toMove("e2e4", MoveFlags::DOUBLE_PAWN_PUSH));
        position.makeMove(toMove("e7e5", MoveFlags::DOUBLE_PAWN_PUSH));
        position.makeMove(toMove("g1f3", MoveFlags::NONE));
        position.makeMove(toMove("b8c6", MoveFlags::NONE));
        position.makeMove(toMove("f1b5", MoveFlags::NONE));
        position.makeMove(toMove("a7a6", MoveFlags::NONE));
        position.makeMove(toMove("b5c6", MoveFlags::NONE));
        position.makeMove(toMove("d7c6", MoveFlags::NONE));
        position.makeMove(toMove("e1g1", MoveFlags::CASTLE));

        std::vector<std::string> problems;
        if (!expected.fen("r1bqkbnr/1pp2ppp/p1p5/4p3/4P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 1 5")) {
            problems.push_back("fen() rejected a test position");
        }
        comparePositions(problems, expected, position);
        return report(name, problems);
    });
}

} // namespace

void runMakeMoveTests() {
    testNormalMoves();
    testDoublePush();
    testEnPassantMoves();
    testPromotion();
    testCastlingMoves();
    testCastlingRights();
    testMoveSequence();
}