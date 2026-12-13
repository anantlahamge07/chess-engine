//  stringToMove tests  (UCI text such as "e2e4" -> the matching legal Move)
//
//  The text only says from, to and the promotion piece. stringToMove has to
//  return the full Move, with the same flags the move generator gives it
//  (CASTLE, EN_PASSANT, DOUBLE_PAWN_PUSH, PROMOTION), because makeMove relies
//  on them. Anything that is not a legal move in the position must be
//  rejected: malformed text, squares off the board, illegal moves, a
//  promotion without a letter.
//
//  ADAPT: these tests assume
//      #include "uci/uci.hpp"
//      std::optional<Move> uci::stringToMove(Position& position, const std::string& text);
//  returning an empty optional when the text is not a legal move. If your
//  header, namespace, name or parameter order is different, change only the
//  #include and the one line in engineStringToMove() below. (A const
//  Position& works too.)
//
//  The strings for the round-trip tests come from moveToString in
//  test_helpers.hpp, so these tests don't depend on your own moveToString.
//
//  Groups:
//    1. normal moves and their flags
//    2. special moves: castling, en passant, double push, promotions
//    3. round trip: every legal move of several positions (and of every
//       position 2 moves deep from the start) is turned into text and back,
//       and must come back exactly the same
//    4. rejected: well-formed but illegal moves
//    5. rejected: malformed text
//    6. the position is unchanged afterwards

#include "test_helpers.hpp"
#include "uci/uci_helpers.hpp"

#include <optional>

namespace {

// The engine's function under test. Change this line if your name differs.
std::optional<Move> engineStringToMove(Position& position, const std::string& text) {
    return uciHelpers::stringToMove(position, text);
}

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
const std::string KIWIPETE_BLACK = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1";
const std::string POSITION_3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
const std::string POSITION_4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
const std::string POSITION_5 = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8";
const std::string PROMOTIONS_WHITE = "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N w - - 0 1";
const std::string PROMOTIONS_BLACK = "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1";
const std::string EN_PASSANT_WHITE = "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3";
const std::string EN_PASSANT_BLACK = "rnbqkbnr/pp1ppppp/8/8/2pPP3/8/PPP2PPP/RNBQKBNR b KQkq d3 0 3";
const std::string CASTLING_ALL = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1";
const std::string CASTLING_ALL_BLACK = "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1";
const std::string CASTLING_NONE = "r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1";
// white bishop on e2 pinned by the black rook on e8
const std::string PINNED = "4r1k1/8/8/8/8/8/4B3/4K3 w - - 0 1";
// white king on e1 in check from the rook on e8
const std::string IN_CHECK = "4r1k1/8/8/8/8/8/8/R3K3 w Q - 0 1";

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

std::string flagName(MoveFlags flag) {
    switch (flag) {
        case MoveFlags::NONE: return "NONE";
        case MoveFlags::EN_PASSANT: return "EN_PASSANT";
        case MoveFlags::PROMOTION: return "PROMOTION";
        case MoveFlags::CASTLE: return "CASTLE";
        case MoveFlags::DOUBLE_PAWN_PUSH: return "DOUBLE_PAWN_PUSH";
    }
    return "?";
}

std::string pieceName(PieceType type) {
    switch (type) {
        case PieceType::NONE: return "NONE";
        case PieceType::PAWN: return "PAWN";
        case PieceType::KNIGHT: return "KNIGHT";
        case PieceType::BISHOP: return "BISHOP";
        case PieceType::ROOK: return "ROOK";
        case PieceType::QUEEN: return "QUEEN";
        case PieceType::KING: return "KING";
    }
    return "?";
}

std::string describe(const Move& m) {
    return squareToString(m.from) + squareToString(m.to) + " (promotion " + pieceName(m.promotion)
           + ", flag " + flagName(m.moveFlags) + ")";
}

bool sameMove(const Move& a, const Move& b) {
    return a.from.square == b.from.square && a.to.square == b.to.square
           && a.promotion == b.promotion && a.moveFlags == b.moveFlags;
}

// Everything that defines a position, so "unchanged" can be checked field by field.
bool samePosition(const Position& a, const Position& b, std::string& difference) {
    for (uint8_t i = 0; i < 64; i++) {
        Piece pa = a.getBoard().retrievePiece(SquareIndex{i});
        Piece pb = b.getBoard().retrievePiece(SquareIndex{i});
        bool emptyA = pa.type == PieceType::NONE, emptyB = pb.type == PieceType::NONE;
        if (emptyA != emptyB || (!emptyA && (pa.type != pb.type || pa.color != pb.color))) {
            difference = "square " + squareToString(SquareIndex{i}) + " changed";
            return false;
        }
    }
    if (a.getSideToMove() != b.getSideToMove()) { difference = "side to move changed"; return false; }
    if (a.getCastlingRights() != b.getCastlingRights()) { difference = "castling rights changed"; return false; }
    if (a.getEnPassantSquare().square != b.getEnPassantSquare().square) { difference = "en passant square changed"; return false; }
    if (a.getHalfMoveCount() != b.getHalfMoveCount()) { difference = "halfmove clock changed"; return false; }
    if (a.getFullMoveCount() != b.getFullMoveCount()) { difference = "fullmove number changed"; return false; }
    return true;
}

// The text must give back exactly this move (all four fields).
void checkMove(const std::string& name, const std::string& fen, const std::string& text,
               PieceType promotion, MoveFlags flag) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::optional<Move> result = engineStringToMove(position, text);
        if (!result.has_value()) return fail(name, "\"" + text + "\" was rejected, but it is legal\n       fen: " + fen);

        Move expected{ .from = sq(text.substr(0, 2)), .to = sq(text.substr(2, 2)),
                       .promotion = promotion, .moveFlags = flag };
        if (sameMove(*result, expected)) return pass(name);
        return fail(name, "\"" + text + "\" gave " + describe(*result) + "\n       expected "
                          + describe(expected) + "\n       fen: " + fen);
    });
}

// The text must be rejected (empty optional).
void checkRejected(const std::string& name, const std::string& fen, const std::string& text) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::optional<Move> result = engineStringToMove(position, text);
        if (!result.has_value()) return pass(name);
        return fail(name, "\"" + text + "\" should be rejected, but gave " + describe(*result)
                          + "\n       fen: " + fen);
    });
}

// Every legal move -> text -> stringToMove must give back the identical move.
bool roundTripOne(const std::string& name, Position& position, const std::string& path, int& count) {
    std::vector<Move> moves = MoveGenerator::pseudoSafeMoves(position);
    for (const Move& move : moves) {
        std::string text = moveToString(move);  // the helper from test_helpers.hpp
        std::optional<Move> result = engineStringToMove(position, text);
        if (!result.has_value()) {
            return fail(name, "\"" + text + "\" was rejected, but it is legal"
                              + (path.empty() ? "" : "\n       after:" + path));
        }
        if (!sameMove(*result, move)) {
            return fail(name, "\"" + text + "\" gave " + describe(*result) + "\n       expected "
                              + describe(move) + (path.empty() ? "" : "\n       after:" + path));
        }
        count++;
    }
    return true;
}

void checkRoundTrip(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        int count = 0;
        if (!roundTripOne(name, position, "", count)) return false;
        return pass(name + " (" + std::to_string(count) + " moves)");
    });
}

// ---------------------------------------------------------------------------
// 1. normal moves

void normalMoveTests() {
    checkMove("single pawn push e2e3", START, "e2e3", PieceType::NONE, MoveFlags::NONE);
    checkMove("knight move g1f3", START, "g1f3", PieceType::NONE, MoveFlags::NONE);
    checkMove("knight move b1a3", START, "b1a3", PieceType::NONE, MoveFlags::NONE);
    checkMove("capture e5f7 (Kiwipete)", KIWIPETE, "e5f7", PieceType::NONE, MoveFlags::NONE);
    checkMove("queen capture f3f6 (Kiwipete)", KIWIPETE, "f3f6", PieceType::NONE, MoveFlags::NONE);
    checkMove("pawn capture g2h3 (Kiwipete)", KIWIPETE, "g2h3", PieceType::NONE, MoveFlags::NONE);
    checkMove("black move a6e2 (Kiwipete)", KIWIPETE_BLACK, "a6e2", PieceType::NONE, MoveFlags::NONE);
    checkMove("king move e1d1 is not castling", KIWIPETE, "e1d1", PieceType::NONE, MoveFlags::NONE);
    checkMove("king move e1f1 is not castling", KIWIPETE, "e1f1", PieceType::NONE, MoveFlags::NONE);
    checkMove("rook move h1g1 is not castling", KIWIPETE, "h1g1", PieceType::NONE, MoveFlags::NONE);
}

// ---------------------------------------------------------------------------
// 2. special moves

void specialMoveTests() {
    checkMove("double pawn push e2e4", START, "e2e4", PieceType::NONE, MoveFlags::DOUBLE_PAWN_PUSH);
    checkMove("double pawn push a2a4", START, "a2a4", PieceType::NONE, MoveFlags::DOUBLE_PAWN_PUSH);
    checkMove("black double pawn push c7c5", KIWIPETE_BLACK, "c7c5", PieceType::NONE, MoveFlags::DOUBLE_PAWN_PUSH);

    checkMove("white short castling e1g1", CASTLING_ALL, "e1g1", PieceType::NONE, MoveFlags::CASTLE);
    checkMove("white long castling e1c1", CASTLING_ALL, "e1c1", PieceType::NONE, MoveFlags::CASTLE);
    checkMove("black short castling e8g8", CASTLING_ALL_BLACK, "e8g8", PieceType::NONE, MoveFlags::CASTLE);
    checkMove("black long castling e8c8", CASTLING_ALL_BLACK, "e8c8", PieceType::NONE, MoveFlags::CASTLE);
    checkMove("castling in Kiwipete e1g1", KIWIPETE, "e1g1", PieceType::NONE, MoveFlags::CASTLE);

    checkMove("white en passant e5f6", EN_PASSANT_WHITE, "e5f6", PieceType::NONE, MoveFlags::EN_PASSANT);
    checkMove("black en passant c4d3", EN_PASSANT_BLACK, "c4d3", PieceType::NONE, MoveFlags::EN_PASSANT);
    checkMove("normal pawn push next to en passant e5e6", EN_PASSANT_WHITE, "e5e6", PieceType::NONE, MoveFlags::NONE);

    checkMove("promotion to queen b7b8q", PROMOTIONS_WHITE, "b7b8q", PieceType::QUEEN, MoveFlags::PROMOTION);
    checkMove("promotion to rook b7b8r", PROMOTIONS_WHITE, "b7b8r", PieceType::ROOK, MoveFlags::PROMOTION);
    checkMove("promotion to bishop b7b8b", PROMOTIONS_WHITE, "b7b8b", PieceType::BISHOP, MoveFlags::PROMOTION);
    checkMove("promotion to knight b7b8n", PROMOTIONS_WHITE, "b7b8n", PieceType::KNIGHT, MoveFlags::PROMOTION);
    checkMove("capture promotion b7a8q", PROMOTIONS_WHITE, "b7a8q", PieceType::QUEEN, MoveFlags::PROMOTION);
    checkMove("capture promotion b7c8n", PROMOTIONS_WHITE, "b7c8n", PieceType::KNIGHT, MoveFlags::PROMOTION);
    checkMove("black promotion to queen g2g1q", PROMOTIONS_BLACK, "g2g1q", PieceType::QUEEN, MoveFlags::PROMOTION);
    checkMove("black promotion to knight g2g1n", PROMOTIONS_BLACK, "g2g1n", PieceType::KNIGHT, MoveFlags::PROMOTION);
    checkMove("black capture promotion g2h1r", PROMOTIONS_BLACK, "g2h1r", PieceType::ROOK, MoveFlags::PROMOTION);
    checkMove("black capture promotion g2f1b", PROMOTIONS_BLACK, "g2f1b", PieceType::BISHOP, MoveFlags::PROMOTION);
}

// ---------------------------------------------------------------------------
// 3. round trip

void roundTripTests() {
    checkRoundTrip("round trip: starting position", START);
    checkRoundTrip("round trip: Kiwipete, white", KIWIPETE);
    checkRoundTrip("round trip: Kiwipete, black", KIWIPETE_BLACK);
    checkRoundTrip("round trip: position 3", POSITION_3);
    checkRoundTrip("round trip: position 4", POSITION_4);
    checkRoundTrip("round trip: position 5", POSITION_5);
    checkRoundTrip("round trip: white promotions", PROMOTIONS_WHITE);
    checkRoundTrip("round trip: black promotions", PROMOTIONS_BLACK);
    checkRoundTrip("round trip: white en passant", EN_PASSANT_WHITE);
    checkRoundTrip("round trip: black en passant", EN_PASSANT_BLACK);

    // every position 2 half-moves deep from the start and from Kiwipete
    for (const auto& [label, fen] : std::vector<std::pair<std::string, std::string>>{
             {"starting position", START}, {"Kiwipete", KIWIPETE}}) {
        const std::string name = "round trip: every position 2 moves deep from the " + label;
        runIsolated(name, [&]() -> bool {
            Position position;
            if (!load(name, position, fen)) return false;
            int count = 0;
            for (const Move& first : MoveGenerator::pseudoSafeMoves(position)) {
                std::optional<UndoInfo> undo1 = position.makeMove(first);
                if (!undo1.has_value()) return fail(name, "makeMove failed for " + moveToString(first));
                if (!roundTripOne(name, position, " " + moveToString(first), count)) return false;
                for (const Move& second : MoveGenerator::pseudoSafeMoves(position)) {
                    std::optional<UndoInfo> undo2 = position.makeMove(second);
                    if (!undo2.has_value()) return fail(name, "makeMove failed for " + moveToString(second));
                    if (!roundTripOne(name, position, " " + moveToString(first) + " " + moveToString(second), count))
                        return false;
                    position.undoMove(second, *undo2);
                }
                position.undoMove(first, *undo1);
            }
            return pass(name + " (" + std::to_string(count) + " moves)");
        }, 15);  // about 100,000 round trips from Kiwipete: slow on purpose, so a longer limit
    }
}

// ---------------------------------------------------------------------------
// 4. well-formed but illegal

void illegalMoveTests() {
    checkRejected("pawn three squares e2e5", START, "e2e5");
    checkRejected("move from an empty square e3e4", START, "e3e4");
    checkRejected("moving the opponent's piece e7e5", START, "e7e5");
    checkRejected("knight to an impossible square g1g3", START, "g1g3");
    checkRejected("capturing an own piece a1a2", START, "a1a2");
    checkRejected("rook through pieces a1a3", START, "a1a3");
    checkRejected("same square e2e2", START, "e2e2");
    checkRejected("null move 0000", START, "0000");

    checkRejected("castling without the right e1g1", CASTLING_NONE, "e1g1");
    checkRejected("castling without the right e1c1", CASTLING_NONE, "e1c1");
    // Chess960 writes castling as "king takes own rook"; standard UCI doesn't,
    // so these are not legal moves here (python-chess would accept them).
    checkRejected("castling as king takes rook e1h1", CASTLING_ALL, "e1h1");
    checkRejected("castling as king takes rook e1a1", CASTLING_ALL, "e1a1");
    checkRejected("castling out of check e1c1", IN_CHECK, "e1c1");

    checkRejected("pinned bishop e2d3", PINNED, "e2d3");
    checkRejected("ignoring check a1a2", IN_CHECK, "a1a2");
    checkRejected("king stays in the rook's line e1e2", IN_CHECK, "e1e2");

    checkRejected("en passant without an en passant square", "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 3", "e5f6");
    checkRejected("en passant on the wrong file e5d6", EN_PASSANT_WHITE, "e5d6");

    checkRejected("promotion without a letter b7b8", PROMOTIONS_WHITE, "b7b8");
    checkRejected("capture promotion without a letter b7a8", PROMOTIONS_WHITE, "b7a8");
    checkRejected("black promotion without a letter g2g1", PROMOTIONS_BLACK, "g2g1");
    checkRejected("promotion to a king b7b8k", PROMOTIONS_WHITE, "b7b8k");
    checkRejected("promotion to a pawn b7b8p", PROMOTIONS_WHITE, "b7b8p");
    checkRejected("promotion letter on a normal move e2e4q", START, "e2e4q");
    checkRejected("promotion letter on a knight move g1f3n", START, "g1f3n");
    checkRejected("unknown promotion letter b7b8x", PROMOTIONS_WHITE, "b7b8x");
}

// ---------------------------------------------------------------------------
// 5. malformed text

void malformedTests() {
    checkRejected("empty string", START, "");
    checkRejected("too short: e2", START, "e2");
    checkRejected("too short: e2e", START, "e2e");
    checkRejected("too long: e2e4e5", START, "e2e4e5");
    checkRejected("file outside the board: i2i4", START, "i2i4");
    checkRejected("rank 0: e0e4", START, "e0e4");
    checkRejected("rank 9: e2e9", START, "e2e9");
    checkRejected("letters only: abcd", START, "abcd");
    checkRejected("digits only: 2224", START, "2224");
    checkRejected("swapped file and rank: 2e4e", START, "2e4e");
    checkRejected("with a dash: e2-e4", START, "e2-e4");
    checkRejected("SAN castling: O-O", CASTLING_ALL, "O-O");
    checkRejected("SAN move: Nf3", START, "Nf3");
    checkRejected("garbage: xyz", START, "xyz");
}

// ---------------------------------------------------------------------------
// 6. position unchanged

void unchangedTests() {
    for (const auto& [label, fen, text] : std::vector<std::tuple<std::string, std::string, std::string>>{
             {"legal move", START, "e2e4"},
             {"castling", KIWIPETE, "e1g1"},
             {"en passant", EN_PASSANT_WHITE, "e5f6"},
             {"promotion", PROMOTIONS_WHITE, "b7a8q"},
             {"illegal move", PINNED, "e2d3"},
             {"malformed text", START, "xyz"}}) {
        const std::string name = "position unchanged after a " + label;
        runIsolated(name, [&]() -> bool {
            Position position, before;
            if (!load(name, position, fen) || !load(name, before, fen)) return false;
            engineStringToMove(position, text);
            std::string difference;
            if (samePosition(position, before, difference)) return pass(name);
            return fail(name, "after \"" + text + "\": " + difference);
        });
    }

    runIsolated("same result when called twice", [&]() -> bool {
        const std::string name = "same result when called twice";
        Position position;
        if (!load(name, position, KIWIPETE)) return false;
        std::optional<Move> first = engineStringToMove(position, "e1c1");
        std::optional<Move> second = engineStringToMove(position, "e1c1");
        if (!first.has_value() || !second.has_value()) return fail(name, "\"e1c1\" was rejected");
        if (sameMove(*first, *second)) return pass(name);
        return fail(name, "first " + describe(*first) + ", then " + describe(*second));
    });
}

} // namespace

void runStringToMoveTests() {
    normalMoveTests();
    specialMoveTests();
    roundTripTests();
    illegalMoveTests();
    malformedTests();
    unchangedTests();
}