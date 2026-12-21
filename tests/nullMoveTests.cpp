//  Null move tests  (Position::makeNullMove / undoNullMove / isInCheck)
//
//  A null move passes the turn: no piece moves, the side to move flips and
//  the en passant square is cleared (it was only valid for this one move).
//  Castling rights and the board stay as they are.
//
//  The hash must match a position loaded from scratch: after a null move,
//  the same position with the other side to move and no en passant square,
//  read with fen(). That catches a missing or extra XOR (side to move,
//  en passant file).
//
//  undoNullMove must restore everything exactly: board, side to move,
//  en passant square, hash and the hash history (which is used for
//  repetition detection).
//
//  Groups:
//    1. after makeNullMove: side flipped, en passant cleared, rest unchanged
//    2. hash after makeNullMove matches fen() of the resulting position
//    3. hash history: one entry pushed, and it is the new hash
//    4. undoNullMove restores everything, also after a normal move on top
//    5. isInCheck

#include "test_helpers.hpp"

#include <string>
#include <vector>

namespace {

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
// white to move, en passant square d6 (black just played d7-d5)
const std::string EP_WHITE = "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3";
// black to move, en passant square e3 (white just played e2-e4)
const std::string EP_BLACK = "rnbqkbnr/pppp1ppp/8/8/3pP3/8/PPP2PPP/RNBQKBNR b KQkq e3 0 3";

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

bool fail(const std::string& name, const std::string& message) {
    std::cout << "[FAIL] " << name << "\n       " << message << "\n";
    return false;
}

bool load(const std::string& name, Position& position, const std::string& fen) {
    if (position.fen(fen)) return true;
    return fail(name, "fen() rejected the test position: " + fen);
}

std::string boardOnly(const Position& position) {
    std::string result;
    for (uint8_t i = 0; i < 64; i++) {
        Piece piece = position.getBoard().retrievePiece(SquareIndex{i});
        result += std::to_string(static_cast<int>(piece.type));
        if (piece.type != PieceType::NONE) result += piece.color == Color::WHITE ? "w" : "b";
        result += ",";
    }
    return result;
}

std::string describe(const Position& position) {
    std::string result = boardOnly(position);
    result += position.getSideToMove() == Color::WHITE ? " w" : " b";
    result += " castling " + std::to_string(position.getCastlingRights());
    result += " ep " + std::to_string(position.getEnPassantSquare().square);
    result += " half " + std::to_string(position.getHalfMoveCount());
    result += " full " + std::to_string(position.getFullMoveCount());
    result += " hash " + std::to_string(position.getHash());
    result += " history";
    for (uint64_t h : position.getHashHistory()) result += " " + std::to_string(h);
    return result;
}

// The FEN of the position after a null move: other side to move, no en passant.
std::string fenAfterNullMove(const std::string& fen) {
    std::vector<std::string> fields;
    std::string field;
    for (char c : fen) {
        if (c == ' ') { fields.push_back(field); field.clear(); }
        else field += c;
    }
    fields.push_back(field);
    fields[1] = fields[1] == "w" ? "b" : "w";
    fields[3] = "-";
    std::string result;
    for (size_t i = 0; i < fields.size(); i++) result += (i ? " " : "") + fields[i];
    return result;
}

//  1. State after makeNullMove

void checkStateAfterNull(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        Color before = position.getSideToMove();
        std::string board = boardOnly(position);
        uint8_t castling = position.getCastlingRights();
        position.makeNullMove();
        std::vector<std::string> problems;
        if (position.getSideToMove() == before) problems.push_back("the side to move did not flip");
        if (position.getEnPassantSquare().square != NO_SQUARE.square)
            problems.push_back("the en passant square was not cleared");
        if (boardOnly(position) != board) problems.push_back("the board changed");
        if (position.getCastlingRights() != castling) problems.push_back("the castling rights changed");
        if (problems.empty()) return pass(name);
        std::string message;
        for (const std::string& p : problems) message += p + "\n       ";
        return fail(name, message + "fen: " + fen);
    });
}

//  2. Hash matches a freshly loaded position

void checkHashAfterNull(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position, expected;
        if (!load(name, position, fen)) return false;
        std::string expectedFen = fenAfterNullMove(fen);
        if (!load(name, expected, expectedFen)) return false;
        position.makeNullMove();
        if (position.getHash() == expected.getHash()) return pass(name);
        return fail(name, "hash after makeNullMove " + std::to_string(position.getHash())
                          + ", hash of " + expectedFen + " is " + std::to_string(expected.getHash()));
    });
}

//  3. Hash history

void checkHistoryAfterNull(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        size_t sizeBefore = position.getHashHistory().size();
        position.makeNullMove();
        const std::vector<uint64_t>& history = position.getHashHistory();
        if (history.size() != sizeBefore + 1)
            return fail(name, "history size " + std::to_string(history.size()) + ", expected "
                              + std::to_string(sizeBefore + 1));
        if (history.back() != position.getHash())
            return fail(name, "the last history entry is not the new hash");
        return pass(name);
    });
}

//  4. undoNullMove restores everything

void checkUndoNull(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::string before = describe(position);
        std::optional<UndoInfo> undo = position.makeNullMove();
        if (!undo.has_value()) return fail(name, "makeNullMove returned no UndoInfo");
        position.undoNullMove(*undo);
        if (describe(position) == before) return pass(name);
        return fail(name, "position after make + undo differs\n       before: " + before
                          + "\n       after:  " + describe(position));
    });
}

// null move, then every legal move for the other side made and undone, then
// undo the null move: everything must be back to the start
void checkUndoNullWithMovesOnTop(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::string before = describe(position);
        std::optional<UndoInfo> undo = position.makeNullMove();
        if (!undo.has_value()) return fail(name, "makeNullMove returned no UndoInfo");
        std::string afterNull = describe(position);
        for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
            std::optional<UndoInfo> moveUndo = position.makeMove(move);
            if (!moveUndo.has_value()) continue;
            position.undoMove(move, *moveUndo);
            if (describe(position) != afterNull)
                return fail(name, "making and undoing " + moveToString(move) + " after the null move changed the position");
        }
        position.undoNullMove(*undo);
        if (describe(position) == before) return pass(name);
        return fail(name, "position after everything was undone differs\n       before: " + before
                          + "\n       after:  " + describe(position));
    });
}

// two null moves in a row and both undone (the search never does this, but
// make/undo should still be exact)
void checkDoubleNull(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::string before = describe(position);
        std::optional<UndoInfo> first = position.makeNullMove();
        std::optional<UndoInfo> second = position.makeNullMove();
        if (!first.has_value() || !second.has_value()) return fail(name, "makeNullMove returned no UndoInfo");
        position.undoNullMove(*second);
        position.undoNullMove(*first);
        if (describe(position) == before) return pass(name);
        return fail(name, "position differs after two null moves were undone");
    });
}

//  5. isInCheck

void checkInCheck(const std::string& name, const std::string& fen, bool expected) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        bool actual = position.isInCheck();
        if (actual == expected) return pass(name);
        return fail(name, std::string("isInCheck returned ") + (actual ? "true" : "false") + ", expected "
                          + (expected ? "true" : "false") + "\n       fen: " + fen);
    });
}

} // namespace

void runNullMoveTests() {
    checkStateAfterNull("null move: side flips, rest unchanged (start position)", START);
    checkStateAfterNull("null move: side flips, en passant cleared (white to move)", EP_WHITE);
    checkStateAfterNull("null move: side flips, en passant cleared (black to move)", EP_BLACK);
    checkStateAfterNull("null move: castling rights unchanged (Kiwipete)", KIWIPETE);

    checkHashAfterNull("null move hash = fen hash (start position)", START);
    checkHashAfterNull("null move hash = fen hash (Kiwipete)", KIWIPETE);
    checkHashAfterNull("null move hash = fen hash (en passant square, white to move)", EP_WHITE);
    checkHashAfterNull("null move hash = fen hash (en passant square, black to move)", EP_BLACK);

    checkHistoryAfterNull("null move pushes the new hash onto the history (start position)", START);
    checkHistoryAfterNull("null move pushes the new hash onto the history (en passant)", EP_WHITE);

    checkUndoNull("undoNullMove restores everything (start position)", START);
    checkUndoNull("undoNullMove restores everything (Kiwipete)", KIWIPETE);
    checkUndoNull("undoNullMove restores everything (en passant, white to move)", EP_WHITE);
    checkUndoNull("undoNullMove restores everything (en passant, black to move)", EP_BLACK);
    checkUndoNullWithMovesOnTop("undoNullMove restores everything after moves on top (Kiwipete)", KIWIPETE);
    checkUndoNullWithMovesOnTop("undoNullMove restores everything after moves on top (en passant)", EP_WHITE);
    checkDoubleNull("two null moves undone in reverse order (en passant)", EP_WHITE);

    checkInCheck("isInCheck: start position", START, false);
    checkInCheck("isInCheck: white in check (position 4)",
                 "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", true);
    checkInCheck("isInCheck: black checkmated", "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1", true);
    checkInCheck("isInCheck: rook check along the rank",
                 "4k3/8/8/8/8/8/8/R3K2r w - - 0 1", true);
    checkInCheck("isInCheck: opponent in check does not count", "4k3/8/8/8/8/8/8/R3K2r b - - 0 1", false);
    checkInCheck("isInCheck: knight check", "4k3/8/8/8/8/5n2/8/4K3 w - - 0 1", true);
}