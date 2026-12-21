//  Search tests  (negamax::negamax(Position&, int depth, int distance, SearchInfo&)
//  from include/search/negamax.hpp)
//
//  negamax returns the score of the position from the point of view of the
//  side to move, looking `depth` half-moves ahead. At depth 0 it returns the
//  evaluation. `distance` is how many half-moves the position is away from
//  the root; the tests start every search with distance 0.
//
//  The tests are about search results, not time management, so every search
//  gets a SearchInfo with a huge time budget (see noTimeLimit below) and is
//  never stopped.
//
//  bestMove(Position&, int depth, SearchInfo&) returns the best move, or an empty
//  std::optional when there is none (checkmate, stalemate). The best-move
//  tests call it and check the move it picks. For the scores of all root
//  moves (mate scores, the stalemating move, failure messages) the tests use
//  a small helper in this file: for every legal move it makes the move,
//  scores it as -negamax(depth - 1, distance 1), and undoes it.
//
//  Mate scores: any score above +50,000 counts as "side to move mates",
//  below -50,000 as "side to move is mated". Stalemate must be exactly 0.
//  Because positions at depth 0 are only evaluated (not checked for mate),
//  a mate in 1 needs depth 2 to be seen, and a mate in 2 needs depth 4.
//
//  Groups:
//    1. basics: depth 0 = evaluation, position unchanged, same result twice
//    2. exact scores at small depths, compared with a reference negamax
//       (python-chess for the moves, the engine's own evalSmarter for the
//       leaves, positions without mates). The references were computed with
//       PeSTO, so they change whenever evalSmarter changes.
//    3. best moves (bestMove): free pieces, a defended pawn, mates, avoiding
//       stalemate, no move when there is none, depth 0 and below, position
//       unchanged
//    4. checkmate and stalemate scores, and faster mates scoring higher

#include "test_helpers.hpp"
#include "search/negamax.hpp"
#include "eval/evaluate.hpp"

#include <chrono>
#include <optional>
#include <set>
#include <utility>

namespace {

constexpr long long MATE_THRESHOLD = 50000;

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
const std::string POSITION_3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
const std::string POSITION_4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";

const std::string MATED = "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1";
const std::string STALEMATE = "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1";
const std::string MATE_IN_1 = "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1";
const std::string MATE_IN_2 = "k7/8/2K5/8/8/8/8/7R w - - 0 1";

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

// A SearchInfo that never runs out of time: all fields set explicitly,
// start time now, budget of about a year.
SearchInfo noTimeLimit() {
    SearchInfo info;
    info.startTime = std::chrono::steady_clock::now();
    info.timeBudget = 365LL * 24 * 60 * 60 * 1000;
    info.stopped = false;
    info.counter = 0;
    return info;
}

long long search(Position& position, int depth, int distance = 0) {
    SearchInfo info = noTimeLimit();
    return static_cast<long long>(negamax::negamax(position, depth, distance, info));
}

std::optional<Move> findBestMove(Position& position, int depth) {
    SearchInfo info = noTimeLimit();
    return negamax::bestMove(position, depth, info);
}

std::string describe(const Position& position) {
    std::string result;
    for (uint8_t i = 0; i < 64; i++) {
        Piece piece = position.getBoard().retrievePiece(SquareIndex{i});
        result += std::to_string(static_cast<int>(piece.type));
        if (piece.type != PieceType::NONE) result += piece.color == Color::WHITE ? "w" : "b";
        result += ",";
    }
    result += position.getSideToMove() == Color::WHITE ? " w" : " b";
    result += " " + std::to_string(position.getCastlingRights());
    result += " " + std::to_string(position.getEnPassantSquare().square);
    result += " " + std::to_string(position.getHalfMoveCount());
    result += " " + std::to_string(position.getFullMoveCount());
    return result;
}

// Every legal move with its score: -negamax(position after the move, depth - 1),
// one half-move away from the root.
std::vector<std::pair<std::string, long long>> scoreRootMoves(Position& position, int depth) {
    std::vector<std::pair<std::string, long long>> result;
    for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) continue;
        long long score = -search(position, depth - 1, 1);
        position.undoMove(move, *undo);
        result.emplace_back(moveToString(move), score);
    }
    return result;
}

std::string join(const std::vector<std::string>& items) {
    std::string result;
    for (const std::string& s : items) result += " " + s;
    return result;
}

std::string listScores(const std::vector<std::pair<std::string, long long>>& scores) {
    std::string result;
    for (const auto& [move, score] : scores) result += " " + move + "=" + std::to_string(score);
    return result;
}

//  1. Basics

void checkDepthZero(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        long long expected = evaluation::evalSmarter(position);
        long long actual = search(position, 0);
        if (actual == expected) return pass(name);
        return fail(name, "evalSmarter " + std::to_string(expected) + ", negamax depth 0 " + std::to_string(actual));
    });
}

void checkUnchanged(const std::string& name, const std::string& fen, int depth) {
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, fen)) return false;
        std::string before = describe(position);
        search(position, depth);
        if (describe(position) == before) return pass(name);
        return fail(name, "the position was changed by negamax");
    });
}

void testBasics() {
    checkDepthZero("depth 0 = evaluation (start position)", START);
    checkDepthZero("depth 0 = evaluation (position 4)", POSITION_4);
    checkDepthZero("depth 0 = evaluation (extra queen, black to move)", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1");
    checkDepthZero("depth 0 = evaluation, even when checkmated", MATED);

    checkUnchanged("position is unchanged after depth 3 (start position)", START, 3);
    checkUnchanged("position is unchanged after depth 2 (Kiwipete)", KIWIPETE, 2);
    checkUnchanged("position is unchanged after depth 3 (position 3)", POSITION_3, 3);
    checkUnchanged("position is unchanged after depth 2 (mate in 1 position)", MATE_IN_1, 2);

    std::string name = "two calls in a row give the same result (Kiwipete, depth 2)";
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, KIWIPETE)) return false;
        long long first = search(position, 2);
        long long second = search(position, 2);
        if (first == second) return pass(name);
        return fail(name, "first " + std::to_string(first) + ", second " + std::to_string(second));
    });
}

//  2. Exact scores

void checkScore(const std::string& name, const std::string& fen, int depth, long long expected) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long actual = search(position, depth);
        if (actual == expected) return pass(fullName);
        return fail(fullName, "expected " + std::to_string(expected) + ", got " + std::to_string(actual)
                              + "\n       fen: " + fen);
    });
}

void testExactScores() {
    checkScore("start position", START, 1, 36);
    checkScore("start position", START, 2, 0);
    checkScore("start position", START, 3, 38);

    checkScore("Kiwipete", KIWIPETE, 1, 455);
    checkScore("Kiwipete", KIWIPETE, 2, 26);

    checkScore("position 3", POSITION_3, 1, 128);
    checkScore("position 3", POSITION_3, 2, 85);
    checkScore("position 3", POSITION_3, 3, 109);
    checkScore("position 3", POSITION_3, 4, 8);

    checkScore("position 4 (white in check)", POSITION_4, 1, 171);
    checkScore("position 4 (white in check)", POSITION_4, 2, -1068);

    const std::string freeQueen = "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1";
    checkScore("free queen", freeQueen, 1, 512);
    checkScore("free queen", freeQueen, 2, 477);
    checkScore("free queen", freeQueen, 3, 512);

    const std::string defendedPawn = "4k3/8/2p5/3p4/8/8/8/3RK3 w - - 0 1";
    checkScore("defended pawn", defendedPawn, 1, 425);
    checkScore("defended pawn", defendedPawn, 2, 334);
    checkScore("defended pawn", defendedPawn, 3, 425);

    const std::string kingTakesKnight = "4k3/8/8/8/8/8/3n4/R3K3 w - - 0 1";
    checkScore("king takes a knight", kingTakesKnight, 1, 530);
    checkScore("king takes a knight", kingTakesKnight, 2, 496);
    checkScore("king takes a knight", kingTakesKnight, 3, 521);
}

//  3. Best moves

// bestMove must return one of the moves in `allowed`. If `minimumScore` is
// given, the best root score (from the helper) must be at least that.
void checkBestMove(const std::string& name, const std::string& fen, int depth,
                   const std::set<std::string>& allowed,
                   std::optional<long long> minimumScore = std::nullopt) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        const std::string before = describe(position);

        std::optional<Move> chosen = findBestMove(position, depth);

        std::vector<std::string> problems;
        if (describe(position) != before) problems.push_back("the position was changed by bestMove");
        if (!chosen.has_value()) {
            problems.push_back("bestMove returned no move");
        } else if (!allowed.count(moveToString(*chosen))) {
            problems.push_back("bestMove chose " + moveToString(*chosen) + ", expected one of:" +
                               join(std::vector<std::string>(allowed.begin(), allowed.end())));
        }
        auto scores = scoreRootMoves(position, depth);
        long long best = -1000000000;
        for (const auto& entry : scores) best = std::max(best, entry.second);
        if (minimumScore && best < *minimumScore) {
            problems.push_back("best score " + std::to_string(best) + ", expected at least "
                               + std::to_string(*minimumScore));
        }
        if (problems.empty()) return pass(fullName);
        std::string message;
        for (const std::string& p : problems) message += p + "\n       ";
        message += "all moves:" + listScores(scores) + "\n       fen: " + fen;
        return fail(fullName, message);
    });
}

// bestMove must return an empty optional (no legal moves).
void checkNoMove(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        std::optional<Move> chosen = findBestMove(position, depth);
        if (!chosen.has_value()) return pass(fullName);
        return fail(fullName, "expected no move (there are no legal moves), but bestMove returned "
                              + moveToString(*chosen) + "\n       fen: " + fen);
    });
}

// For depth 0 or below there is nothing sensible to search, but bestMove
// must still finish (no endless recursion) and must not return an illegal
// move. Whether it returns no move or a shallow best move is up to you.
void checkBadDepth(const std::string& name, int depth) {
    std::string fullName = name + " (depth " + std::to_string(depth) + ")";
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, START)) return false;
        std::optional<Move> chosen = findBestMove(position, depth);
        if (!chosen.has_value()) return pass(fullName);
        for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
            if (moveToString(move) == moveToString(*chosen)) return pass(fullName);
        }
        return fail(fullName, "bestMove returned " + moveToString(*chosen) + ", which is not a legal move");
    });
}

void testBestMoves() {
    checkBestMove("takes a free queen", "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1", 1, { "d1d5" });
    checkBestMove("king takes a free knight", "4k3/8/8/8/8/8/3n4/R3K3 w - - 0 1", 2, { "e1d2" });
    checkBestMove("does not take a defended pawn with the rook", "4k3/8/2p5/3p4/8/8/8/3RK3 w - - 0 1", 2,
                  { "e1f2", "e1f1", "e1e2", "e1d2", "d1d4", "d1d3", "d1d2", "d1c1", "d1b1", "d1a1" });

    checkBestMove("finds mate in 1 (back rank, white)", MATE_IN_1, 2, { "a1a8" }, MATE_THRESHOLD);
    checkBestMove("finds mate in 1 (back rank, black)", "r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1", 2,
                  { "a8a1" }, MATE_THRESHOLD);
    checkBestMove("finds mate in 1 with the queen", "7k/8/6K1/8/8/8/8/5Q2 w - - 0 1", 2,
                  { "f1f8" }, MATE_THRESHOLD);
    checkBestMove("finds mate in 2", MATE_IN_2, 4, { "c6c7", "c6b6" }, MATE_THRESHOLD);

    checkBestMove("returns a legal move in the start position", START, 3,
                  { "a2a3", "a2a4", "b2b3", "b2b4", "c2c3", "c2c4", "d2d3", "d2d4", "e2e3", "e2e4",
                    "f2f3", "f2f4", "g2g3", "g2g4", "h2h3", "h2h4", "b1a3", "b1c3", "g1f3", "g1h3" });

    checkNoMove("no move when checkmated", MATED, 1);
    checkNoMove("no move when checkmated", MATED, 3);
    checkNoMove("no move in stalemate", STALEMATE, 1);
    checkNoMove("no move in stalemate", STALEMATE, 3);

    checkBadDepth("finishes and returns no illegal move", 0);
    checkBadDepth("finishes and returns no illegal move", -1);

    std::string name = "a stalemating move scores 0 (Qf7 stalemates), depth 2";
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, "7k/8/6K1/8/8/8/8/5Q2 w - - 0 1")) return false;
        for (const auto& [move, score] : scoreRootMoves(position, 2)) {
            if (move != "f1f7") continue;
            if (score == 0) return pass(name);
            return fail(name, "f1f7 scores " + std::to_string(score) + ", expected 0 (stalemate is a draw)");
        }
        return fail(name, "f1f7 is not among the legal moves");
    });
}

//  4. Checkmate and stalemate

void checkMated(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long score = search(position, depth);
        if (score <= -MATE_THRESHOLD) return pass(fullName);
        return fail(fullName, "score " + std::to_string(score) + ", expected a mate score (at most -"
                              + std::to_string(MATE_THRESHOLD) + ")");
    });
}

void testMateAndStalemate() {
    checkMated("checkmated side to move gets a mate score", MATED, 1);
    checkMated("checkmated side to move gets a mate score", MATED, 3);
    checkMated("checkmated side to move gets a mate score (fool's mate)",
               "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3", 2);

    checkScore("stalemate is 0", STALEMATE, 1, 0);
    checkScore("stalemate is 0", STALEMATE, 3, 0);
    checkScore("stalemate is 0 (black to move, white has extra material)",
               "k7/1nK5/1P6/3Q4/8/8/8/8 b - - 0 1", 2, 0);

    std::string name = "a faster mate scores higher (mate in 1 > mate in 2, both at depth 4)";
    runIsolated(name, [&]() -> bool {
        Position fast, slow;
        if (!load(name, fast, MATE_IN_1) || !load(name, slow, MATE_IN_2)) return false;
        long long fastScore = search(fast, 4);
        long long slowScore = search(slow, 4);
        if (fastScore >= MATE_THRESHOLD && slowScore >= MATE_THRESHOLD && fastScore > slowScore) return pass(name);
        return fail(name, "mate in 1 scores " + std::to_string(fastScore) + ", mate in 2 scores "
                          + std::to_string(slowScore)
                          + " (both should be mate scores, the faster mate higher)");
    });
}

} // namespace

void runSearchTests() {
    testBasics();
    testExactScores();
    testBestMoves();
    testMateAndStalemate();
}