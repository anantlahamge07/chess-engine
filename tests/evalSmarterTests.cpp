//  PeSTO evaluation tests  (evaluation::evalSmarter(const Position&) from include/eval/evaluate.hpp)
//
//  evalSmarter is expected to work like eval: it returns a score in
//  centipawns from the point of view of the SIDE TO MOVE (positive = good for
//  the side to move), so negamax/alphaBeta can use it directly.
//
//  Groups:
//    1. rules that hold for any evaluation: symmetric positions are 0, a
//       position and its color-flipped mirror get the same score, flipping only
//       the side to move negates the score, and the rest of the FEN (castling,
//       en passant, counters) doesn't matter
//    2. exact PeSTO values: material + piece-square tables + tapered blend with
//       game phase (N = 1, B = 1, R = 2, Q = 4, capped at 24). The numbers
//       were computed with an independent reference implementation of PeSTO
//       using the tables in include/utils/piece_square_tables.hpp. The first
//       one is worked out by hand in the comment, so you can follow it.
//    3. behaviour: comparisons that show the tables and the taper do what they
//       are meant to (central pawns, central knights, castled king in the
//       middlegame, active king in the endgame)
//
//  If a group-2 test fails but group 1 passes, look at: piece type -> array
//  index, the phase increments, the cap at 24 and the integer blend.
//  If the mirror tests fail, look at the sq ^ 56 flip and the color indices.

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
        int actual = evaluation::evalSmarter(position);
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
        int a = evaluation::evalSmarter(original);
        int b = evaluation::evalSmarter(flipped);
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
        int a = evaluation::evalSmarter(white);
        int b = evaluation::evalSmarter(black);
        if (a == -b) return pass(name);
        return fail(name, "white to move " + std::to_string(a) + ", black to move " + std::to_string(b)
                          + " (expected opposite signs)\n       fen: " + whiteFen);
    });
}

// Two positions with the same side to move: `better` must score strictly higher.
void checkBetter(const std::string& name, const std::string& betterFen, const std::string& worseFen) {
    runIsolated(name, [&]() -> bool {
        Position better, worse;
        if (!load(name, better, betterFen) || !load(name, worse, worseFen)) return false;
        int a = evaluation::evalSmarter(better);
        int b = evaluation::evalSmarter(worse);
        if (a > b) return pass(name);
        return fail(name, "expected " + std::to_string(a) + " > " + std::to_string(b)
                          + "\n       better: " + betterFen + "\n       worse:  " + worseFen);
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
    "4k3/8/8/8/3N4/8/8/4K3 w - - 0 1",
};

//  1. Rules that hold for any evaluation

void testSymmetry() {
    checkScore("start position is 0 (white to move)", START, 0);
    checkScore("start position is 0 (black to move)",
               "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", 0);
    checkScore("only kings on mirrored squares is 0", "4k3/8/8/8/8/8/8/4K3 w - - 0 1", 0);
    checkScore("symmetric middlegame is 0",
               "r1bqkb1r/pppp1ppp/2n2n2/4p3/4P3/2N2N2/PPPP1PPP/R1BQKB1R w KQkq - 4 4", 0);
    checkScore("symmetric castled position is 0",
               "rnbq1rk1/ppppbppp/5n2/4p3/4P3/5N2/PPPPBPPP/RNBQ1RK1 w - - 0 1", 0);

    // These catch a wrong sq ^ 56 flip (flipping Black instead of White, or
    // both, or neither) and swapped color indices.
    for (const std::string& fen : POSITIONS) {
        checkMirror("mirrored position has the same score: " + fen, fen);
    }

    // These catch a missing "negate when Black is to move".
    checkSideFlip("side to move flips the sign (extra queen)",
                  "4k3/8/8/8/8/8/8/3QK3 w - - 0 1", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1");
    checkSideFlip("side to move flips the sign (Kiwipete)",
                  "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                  "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1");

    // Only the board and the side to move matter, not the rest of the FEN.
    checkScore("castling rights, en passant and counters don't matter",
               "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 37 60", 0);
}

//  2. Exact PeSTO values

void testExactValues() {
    // Worked out by hand: only a pawn and kings -> phase 0 -> pure endgame score.
    //   White pawn e2: eg value 94 + eg_pawn_table[e2 ^ 56 = 52] = 13  -> 107
    //   White king e1: eg_king_table[e1 ^ 56 = 60] = -28
    //   Black king e8: eg_king_table[e8 = 60]       = -28  (cancels out)
    //   score = 107
    checkScore("pawn e2 vs bare king = 107 (endgame, hand-computed)",
               "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1", 107);

    // Phase 1 (one knight): 1/24 middlegame, 23/24 endgame.
    // A wrong phase increment for the knight changes this number.
    checkScore("knight b1 vs bare king = 233 (phase 1)", "4k3/8/8/8/8/8/8/1N2K3 w - - 0 1", 233);
    checkScore("knight d4 vs bare king = 307 (phase 1)", "4k3/8/8/8/3N4/8/8/4K3 w - - 0 1", 307);

    // Phase 4 (one queen).
    checkScore("queen d1 vs bare king = 916 (phase 4)", "4k3/8/8/8/8/8/8/3QK3 w - - 0 1", 916);
    checkScore("queen d1 vs bare king, black to move = -916", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1", -916);

    // Phase 8: queen against two rooks.
    checkScore("queen vs two rooks = -26 (phase 8)", "r3k2r/8/8/8/8/8/8/3QK3 w - - 0 1", -26);

    // Phase 12 (three queens).
    checkScore("two queens vs one queen = 965 (phase 12)", "3qk3/8/8/8/8/8/8/2QQK3 w - - 0 1", 965);

    // Phase 24: full middlegame weight.
    checkScore("after 1. e4, black to move = -32 (phase 24)",
               "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1", -32);
    checkScore("after 1. e3, black to move = -18 (phase 24)",
               "rnbqkbnr/pppppppp/8/8/8/4P3/PPPP1PPP/RNBQKBNR b KQkq - 0 1", -18);
    checkScore("Kiwipete = 56 (phase 24)",
               "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 56);

    // Phase 44 after promotions: must be capped at 24, otherwise the
    // endgame weight (24 - phase) goes negative.
    checkScore("phase above 24 is capped (6 queens vs 5) = 1024",
               "1qqqkqq1/8/8/8/8/8/8/QQQQKQQ1 w - - 0 1", 1024);
}

//  3. Behaviour

void testBehaviour() {
    // Same side to move (Black) in both, so a higher score here means better for Black.
    // From White's view: e4 should be better than e3, so Black's score after e4 is lower.
    checkBetter("1. e4 is better for White than 1. e3",
                "rnbqkbnr/pppppppp/8/8/8/4P3/PPPP1PPP/RNBQKBNR b KQkq - 0 1",
                "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");

    checkBetter("knight in the centre beats knight in the corner",
                "4k3/8/8/8/3N4/8/8/4K3 w - - 0 1",
                "4k3/8/8/8/8/8/8/N3K3 w - - 0 1");

    // Middlegame: the king should be safe on g1 rather than standing on e1.
    checkBetter("middlegame: castled king beats king in the centre",
                "rnbq1rk1/ppppbppp/5n2/4p3/4P3/5N2/PPPPBPPP/RNBQ1RK1 w - - 0 1",
                "rnbq1rk1/ppppbppp/5n2/4p3/4P3/5N2/PPPPBPPP/RNBQK2R w - - 0 1");

    // Endgame: the king should come to the centre.
    checkBetter("endgame: central king beats king in the corner",
                "4k3/p7/8/8/4K3/8/P7/8 w - - 0 1",
                "4k3/p7/8/8/8/8/P7/K7 w - - 0 1");

    // The taper itself: the same king move to e4 is bad with queens and rooks
    // on the board, but good once only pawns are left.
    checkBetter("with queens on: king on e1 beats king on e4",
                "r2qk2r/8/8/8/8/8/8/R2QK2R w - - 0 1",
                "r2qk2r/8/8/8/4K3/8/8/R2Q3R w - - 0 1");
}

} // namespace

void runEvalSmarterTests() {
    testSymmetry();
    testExactValues();
    testBehaviour();
}