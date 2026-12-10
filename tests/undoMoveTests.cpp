// ============================================================================
//  undoMove tests
//
//  The rule: after makeMove and then undoMove, the position must be identical
//  to the one before, in every field: board, side to move, castling rights,
//  en passant square, halfmove clock and fullmove number.
//
//  Three kinds of tests:
//    1. one move, made and undone
//    2. a whole line of moves, undone one by one in reverse order
//    3. every move the generator finds, several moves deep
//
//  These tests use makeMove, so the makeMove tests have to pass first.
// ============================================================================

#include "test_helpers.hpp"

#include <optional>
#include <utility>

namespace {

// "e2e4" or "e7e8q" plus a flag -> Move
Move toMove(const std::string& text, MoveFlags flag) {
    PieceType promotion = text.size() > 4 ? charToPiece(text[4]).type : PieceType::NONE;
    return Move{ sq(text.substr(0, 2)), sq(text.substr(2, 2)), promotion, flag };
}

// FEN letter of the piece on a square, "empty" if there is none
std::string pieceOn(const Position& position, SquareIndex square) {
    Piece piece = position.getBoard().retrievePiece(square);
    if (piece.type == PieceType::NONE) return "empty";
    const char* letters = " PNBRQK";  // indexed by PieceType: NONE, PAWN, ..., KING
    char letter = letters[static_cast<int>(piece.type)];
    if (piece.color == Color::BLACK) letter = static_cast<char>(letter - 'A' + 'a');
    return std::string(1, letter);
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

// Lists every difference between the position before the move and after undoing it.
std::vector<std::string> differences(const Position& before, const Position& undone) {
    std::vector<std::string> result;
    auto compare = [&](const std::string& what, const std::string& expected, const std::string& actual) {
        if (expected != actual) {
            result.push_back(what + ": expected " + expected + ", got " + actual);
        }
    };
    for (uint8_t i = 0; i < 64; i++) {
        SquareIndex square{i};
        compare(squareToString(square), pieceOn(before, square), pieceOn(undone, square));
    }
    compare("side to move",
            before.getSideToMove() == Color::WHITE ? "white" : "black",
            undone.getSideToMove() == Color::WHITE ? "white" : "black");
    compare("castling rights",
            castlingName(before.getCastlingRights()), castlingName(undone.getCastlingRights()));
    compare("en passant square",
            enPassantName(before.getEnPassantSquare()), enPassantName(undone.getEnPassantSquare()));
    compare("halfmove clock",
            std::to_string(before.getHalfMoveCount()), std::to_string(undone.getHalfMoveCount()));
    compare("fullmove number",
            std::to_string(before.getFullMoveCount()), std::to_string(undone.getFullMoveCount()));
    return result;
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

// ---------------------------------------------------------------------------
//  1. One move, made and undone
// ---------------------------------------------------------------------------

void checkUndo(const std::string& name, const std::string& fen,
               const std::string& text, MoveFlags flag) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return report(name, { "fen() rejected the test position" });
        const Position before = position;

        Move move = toMove(text, flag);
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) return report(name, { "makeMove returned nullopt for a valid move" });
        position.undoMove(move, *undo);

        return report(name, differences(before, position));
    });
}

void testUndoNormalMoves() {
    checkUndo("undo normal: white knight g1f3",
              "4k3/8/8/8/8/8/8/4K1N1 w - - 3 7", "g1f3", MoveFlags::NONE);
    checkUndo("undo normal: black knight g8f6 (fullmove goes back)",
              "4k1n1/8/8/8/8/8/8/4K3 b - - 3 7", "g8f6", MoveFlags::NONE);
    checkUndo("undo normal: pawn push (halfmove clock comes back)",
              "4k3/8/8/8/8/8/4P3/4K3 w - - 9 20", "e2e3", MoveFlags::NONE);
    checkUndo("undo normal: old en passant square comes back",
              "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1", "g8f6", MoveFlags::NONE);
    checkUndo("undo capture: white rook takes knight",
              "4k3/8/8/3n4/8/8/8/3RK3 w - - 5 10", "d1d5", MoveFlags::NONE);
    checkUndo("undo capture: black bishop takes queen",
              "4k3/8/8/8/3b4/8/5Q2/4K3 b - - 5 10", "d4f2", MoveFlags::NONE);
    checkUndo("undo double push: white e2e4",
              "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", "e2e4", MoveFlags::DOUBLE_PAWN_PUSH);
    checkUndo("undo double push: black d7d5, en passant square is e3 again",
              "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1", "d7d5", MoveFlags::DOUBLE_PAWN_PUSH);
}

void testUndoEnPassant() {
    checkUndo("undo en passant: white e5d6",
              "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 3", "e5d6", MoveFlags::EN_PASSANT);
    checkUndo("undo en passant: white e5f6",
              "4k3/8/8/4Pp2/8/8/8/4K3 w - f6 0 3", "e5f6", MoveFlags::EN_PASSANT);
    checkUndo("undo en passant: black d4e3",
              "4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 3", "d4e3", MoveFlags::EN_PASSANT);
    checkUndo("undo en passant: black d4c3",
              "4k3/8/8/8/2Pp4/8/8/4K3 b - c3 0 3", "d4c3", MoveFlags::EN_PASSANT);
}

void testUndoPromotion() {
    checkUndo("undo promotion: white a7a8 to queen",
              "4k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7a8q", MoveFlags::PROMOTION);
    checkUndo("undo promotion: black h2h1 to knight",
              "4k3/8/8/8/8/8/7p/4K3 b - - 4 40", "h2h1n", MoveFlags::PROMOTION);
    checkUndo("undo promotion: white captures on b8",
              "1r2k3/P7/8/8/8/8/8/4K3 w - - 4 40", "a7b8q", MoveFlags::PROMOTION);
    checkUndo("undo promotion: capture on h8, black's kingside right comes back",
              "r3k2r/6P1/8/8/8/8/8/4K3 w kq - 4 40", "g7h8q", MoveFlags::PROMOTION);
}

void testUndoCastling() {
    const std::string white = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 5 10";
    const std::string black = "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 5 10";

    checkUndo("undo castling: white kingside",  white, "e1g1", MoveFlags::CASTLE);
    checkUndo("undo castling: white queenside", white, "e1c1", MoveFlags::CASTLE);
    checkUndo("undo castling: black kingside",  black, "e8g8", MoveFlags::CASTLE);
    checkUndo("undo castling: black queenside", black, "e8c8", MoveFlags::CASTLE);

    checkUndo("undo rights: king move e1e2",    white, "e1e2", MoveFlags::NONE);
    checkUndo("undo rights: rook takes rook a1a8", white, "a1a8", MoveFlags::NONE);

    // Only some rights existed before, so undo must not simply set all of them
    checkUndo("undo rights: only K and q existed before",
              "r3k2r/8/8/8/8/8/8/R3K2R w Kq - 5 10", "e1g1", MoveFlags::CASTLE);
}

// ---------------------------------------------------------------------------
//  2. A line of moves, undone in reverse order
// ---------------------------------------------------------------------------

void checkLine(const std::string& name, const std::string& fen,
               const std::vector<std::pair<std::string, MoveFlags>>& line) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return report(name, { "fen() rejected the test position" });

        std::vector<Position> history;   // the position before each move
        std::vector<UndoInfo> undos;
        for (const auto& [text, flag] : line) {
            history.push_back(position);
            std::optional<UndoInfo> undo = position.makeMove(toMove(text, flag));
            if (!undo.has_value()) return report(name, { "makeMove returned nullopt for " + text });
            undos.push_back(*undo);
        }
        for (size_t i = line.size(); i-- > 0;) {
            position.undoMove(toMove(line[i].first, line[i].second), undos[i]);
            std::vector<std::string> problems = differences(history[i], position);
            if (!problems.empty()) {
                problems.insert(problems.begin(), "first wrong after undoing " + line[i].first);
                return report(name, problems);
            }
        }
        return report(name, {});
    });
}

void testUndoLines() {
    checkLine("undo line: 1.e4 e5 2.Nf3 Nc6 3.Bb5 a6 4.Bxc6 dxc6 5.O-O",
              "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
              { {"e2e4", MoveFlags::DOUBLE_PAWN_PUSH}, {"e7e5", MoveFlags::DOUBLE_PAWN_PUSH},
                {"g1f3", MoveFlags::NONE}, {"b8c6", MoveFlags::NONE},
                {"f1b5", MoveFlags::NONE}, {"a7a6", MoveFlags::NONE},
                {"b5c6", MoveFlags::NONE}, {"d7c6", MoveFlags::NONE},
                {"e1g1", MoveFlags::CASTLE} });

    checkLine("undo line: en passant, then the pawn runs through and promotes",
              "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
              { {"e2e4", MoveFlags::DOUBLE_PAWN_PUSH}, {"a7a6", MoveFlags::NONE},
                {"e4e5", MoveFlags::NONE}, {"d7d5", MoveFlags::DOUBLE_PAWN_PUSH},
                {"e5d6", MoveFlags::EN_PASSANT}, {"a6a5", MoveFlags::NONE},
                {"d6c7", MoveFlags::NONE}, {"a5a4", MoveFlags::NONE},
                {"c7b8q", MoveFlags::PROMOTION} });
}

// ---------------------------------------------------------------------------
//  3. Every generated move, several moves deep
// ---------------------------------------------------------------------------

// Makes and undoes every move, and stops at the first one that goes wrong.
// path collects the moves that led there.
bool everyMoveUndoes(Position& position, int depth, std::string path,
                     std::vector<std::string>& problems) {
    if (depth == 0) return true;
    const Position before = position;
    for (const Move& move : MoveGenerator::generatePseudoLegalMoves(position)) {
        const std::string line = path + " " + moveToString(move);
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) {
            problems = { "makeMove returned nullopt after:" + line };
            return false;
        }
        if (!everyMoveUndoes(position, depth - 1, line, problems)) return false;
        position.undoMove(move, *undo);
        problems = differences(before, position);
        if (!problems.empty()) {
            problems.insert(problems.begin(), "wrong after undoing the last move of:" + line);
            return false;
        }
    }
    return true;
}

void checkEveryMove(const std::string& name, const std::string& fen, int depth) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!position.fen(fen)) return report(name, { "fen() rejected the test position" });
        std::vector<std::string> problems;
        everyMoveUndoes(position, depth, "", problems);
        return report(name, problems);
    });
}

void testUndoEveryMove() {
    checkEveryMove("undo every move: start position, 2 deep",
                   "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2);
    checkEveryMove("undo every move: Kiwipete (castling, captures), 2 deep",
                   "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2);
    checkEveryMove("undo every move: pawn endgame (en passant), 3 deep",
                   "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3);
    checkEveryMove("undo every move: many promotions, 2 deep",
                   "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1", 2);
}

} // namespace

void runUndoMoveTests() {
    testUndoNormalMoves();
    testUndoEnPassant();
    testUndoPromotion();
    testUndoCastling();
    testUndoLines();
    testUndoEveryMove();
}