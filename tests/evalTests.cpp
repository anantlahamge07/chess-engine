// ============================================================================
//  Evaluation tests  (evaluation::eval(const Position&) from include/eval/evaluate.hpp)
//
//  eval returns a score in centipawns from the point of view of the side to
//  move: positive means good for the side to move.
//
//  Groups:
//    1. rules that hold for any evaluation, whatever the piece values:
//       symmetric positions are 0, a position and its color-flipped mirror
//       get the same score, and the score is independent of castling rights,
//       en passant square and move counters
//    2. material: the exact values P = 100, N = 320, B = 330, R = 500,
//       Q = 900, K = 0. If you change the values (or add piece-square
//       tables later), the expected numbers in this group have to change too;
//       group 1 stays as it is.
//
//  Note: "flipping only the side to move negates the score" holds as long
//  as there is no bonus for having the move (a "tempo" bonus). If you add
//  one later, remove that test.
// ============================================================================

#include "test_helpers.hpp"
#include "eval/evaluate.hpp"

#include <cctype>
#include <sstream>

namespace {

bool pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    return true;
}

bool fail(const std::string& name, const std::string& message) {
    std::cout << "[FAIL] " << name << "\n       " << message << "\n";
    return false;
}

// Loads `fen` into `position`; prints a FAIL and returns false if fen() rejects it.
bool load(const std::string& name, Position& position, const std::string& fen) {
    if (position.fen(fen)) return true;
    return fail(name, "fen() rejected the test position: " + fen);
}

// The same position with the colors swapped: rank 1 <-> rank 8, white <-> black
// pieces, the other side to move, castling rights and en passant square mirrored.
std::string mirrorFen(const std::string& fen) {
    std::istringstream in(fen);
    std::string board, side, castling, enPassant, halfmove, fullmove;
    in >> board >> side >> castling >> enPassant >> halfmove >> fullmove;

    std::vector<std::string> ranks;
    std::stringstream rankStream(board);
    for (std::string rank; std::getline(rankStream, rank, '/');) ranks.push_back(rank);
    std::string mirroredBoard;
    for (size_t i = ranks.size(); i-- > 0;) {
        for (char c : ranks[i]) {
            if (std::isupper(static_cast<unsigned char>(c))) mirroredBoard += static_cast<char>(std::tolower(c));
            else if (std::islower(static_cast<unsigned char>(c))) mirroredBoard += static_cast<char>(std::toupper(c));
            else mirroredBoard += c;
        }
        if (i > 0) mirroredBoard += '/';
    }

    std::string mirroredCastling;
    if (castling == "-") {
        mirroredCastling = "-";
    } else {
        for (char c : std::string("KQkq")) {
            char original = std::isupper(static_cast<unsigned char>(c))
                ? static_cast<char>(std::tolower(c)) : static_cast<char>(std::toupper(c));
            if (castling.find(original) != std::string::npos) mirroredCastling += c;
        }
    }

    std::string mirroredEnPassant = enPassant;
    if (enPassant != "-") mirroredEnPassant[1] = enPassant[1] == '3' ? '6' : '3';

    return mirroredBoard + " " + (side == "w" ? "b" : "w") + " " + mirroredCastling + " "
           + mirroredEnPassant + " " + halfmove + " " + fullmove;
}

void checkScore(const std::string& name, const std::string& fen, int expected) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        int actual = evaluation::eval(position);
        if (actual == expected) return pass(name);
        return fail(name, "expected " + std::to_string(expected) + ", got " + std::to_string(actual)
                          + "\n       fen: " + fen);
    });
}

void checkMirror(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        std::string mirrored = mirrorFen(fen);
        Position original, flipped;
        if (!load(name, original, fen) || !load(name, flipped, mirrored)) return false;
        int a = evaluation::eval(original);
        int b = evaluation::eval(flipped);
        if (a == b) return pass(name);
        return fail(name, "original " + std::to_string(a) + ", mirrored " + std::to_string(b)
                          + "\n       fen:      " + fen + "\n       mirrored: " + mirrored);
    });
}

// Same board, only the side to move changed: the score must change its sign.
void checkSideFlip(const std::string& name, const std::string& whiteFen, const std::string& blackFen) {
    runIsolated(name, [&]() -> bool {
        Position white, black;
        if (!load(name, white, whiteFen) || !load(name, black, blackFen)) return false;
        int a = evaluation::eval(white);
        int b = evaluation::eval(black);
        if (a == -b) return pass(name);
        return fail(name, "white to move " + std::to_string(a) + ", black to move " + std::to_string(b)
                          + " (expected opposite signs)\n       fen: " + whiteFen);
    });
}

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::vector<std::string> POSITIONS = {
    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
    "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
    "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
    "4k3/8/8/8/8/8/8/3QK3 w - - 0 1",
    "6k1/5ppp/8/8/8/2N5/PP3PPP/R5K1 b - - 0 1",
    "1k6/8/8/3n4/8/8/2B5/1K6 w - - 0 1",
    "8/3P4/8/8/8/8/5p2/K6k b - - 0 1",
};

// ---------------------------------------------------------------------------
//  1. Rules that hold for any evaluation
// ---------------------------------------------------------------------------

void testSymmetry() {
    checkScore("start position is 0 (white to move)", START, 0);
    checkScore("start position is 0 (black to move)",
               "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", 0);
    checkScore("only kings is 0", "4k3/8/8/8/8/8/8/4K3 w - - 0 1", 0);
    checkScore("symmetric middlegame is 0",
               "r1bqkb1r/pppp1ppp/2n2n2/4p3/4P3/2N2N2/PPPP1PPP/R1BQKB1R w KQkq - 4 4", 0);

    for (const std::string& fen : POSITIONS) {
        checkMirror("mirrored position has the same score: " + fen, fen);
    }

    checkSideFlip("side to move flips the sign (extra queen)",
                  "4k3/8/8/8/8/8/8/3QK3 w - - 0 1", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1");
    checkSideFlip("side to move flips the sign (position 4)",
                  "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
                  "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 b kq - 0 1");

    // Only the board and the side to move matter, not the rest of the FEN.
    checkScore("castling rights, en passant and counters don't matter",
               "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w - d6 37 60", 0);
}

// ---------------------------------------------------------------------------
//  2. Material values
// ---------------------------------------------------------------------------

void testMaterial() {
    // One extra piece for White, White to move: exactly the piece's value.
    checkScore("extra pawn = 100", "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1", 100);
    checkScore("extra knight = 320", "4k3/8/8/8/8/8/8/1N2K3 w - - 0 1", 320);
    checkScore("extra bishop = 330", "4k3/8/8/8/8/8/8/2B1K3 w - - 0 1", 330);
    checkScore("extra rook = 500", "4k3/8/8/8/8/8/8/R3K3 w - - 0 1", 500);
    checkScore("extra queen = 900", "4k3/8/8/8/8/8/8/3QK3 w - - 0 1", 900);

    // The same extra piece seen by the other side.
    checkScore("extra white queen, black to move = -900", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1", -900);
    checkScore("extra black rook, white to move = -500", "r3k3/8/8/8/8/8/8/4K3 w - - 0 1", -500);
    checkScore("extra black rook, black to move = 500", "r3k3/8/8/8/8/8/8/4K3 b - - 0 1", 500);

    // Several pieces added up.
    checkScore("rook + knight against bishop = 490", "2b1k3/8/8/8/8/8/8/RN2K3 w - - 0 1", 490);
    checkScore("bishop against knight = 10", "1k6/8/8/3n4/8/8/2B5/1K6 w - - 0 1", 10);
    checkScore("queen against two rooks = -100", "r3k2r/8/8/8/8/8/8/3QK3 w - - 0 1", -100);
    checkScore("two queens after a promotion = 900", "3qk3/8/8/8/8/8/8/2QQK3 w - - 0 1", 900);
    checkScore("white has rook, knight and 2 extra pawns, black to move = -1020",
               "6k1/5ppp/8/8/8/2N5/PP3PPP/R5K1 b - - 0 1", -1020);

    // Full positions.
    checkScore("Kiwipete: equal material = 0",
               "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 0);
    checkScore("position 4: white is a pawn up = 100",
               "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 100);
    checkScore("after 1. e4 d5 2. exd5, black to move = -100",
               "rnbqkbnr/ppp1pppp/8/3P4/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 2", -100);
}

} // namespace

void runEvalTests() {
    testSymmetry();
    testMaterial();
}