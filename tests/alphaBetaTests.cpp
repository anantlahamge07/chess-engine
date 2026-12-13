//  Alpha-beta tests  (include/search/alphabeta.hpp)
//
//  Expected signatures:
//    int64_t AlphaBeta::alphaBeta(Position&, int depth, int distance,
//                                 SearchInfo&, int64_t alpha, int64_t beta)
//    std::optional<Move> AlphaBeta::bestMove(Position&, int depth, SearchInfo&)
//
//  Alpha-beta must give exactly the same results as plain negamax; it only
//  searches fewer nodes. So almost every test here compares against
//  negamax::negamax, which serves as the reference.
//
//  Groups:
//    1. same score as negamax with the full window (-INF, +INF)
//    2. window rules: with a narrow window the result may only be a bound,
//       but it must be on the correct side
//         true score <= alpha  ->  result <= alpha   (fail low)
//         true score >= beta   ->  result >= beta    (fail high)
//         in between           ->  result == true score
//       (holds for fail-hard and fail-soft alike)
//    3. the position is unchanged afterwards, also with narrow windows where
//       cutoffs happen (catches a return before undoMove)
//    4. bestMove: plays a move with the best negamax score, finds mates,
//       returns no move when there is none
//    5. alpha-beta visits fewer nodes than negamax
//    6. time limit: with a budget of 0 ms the search stops, bestMove returns
//       no move and the position is unchanged
//
//  Searches in groups 1-5 get an unlimited time budget, so time management
//  never interferes with the results.

#include "test_helpers.hpp"
#include "search/alphabeta.hpp"
#include "search/negamax.hpp"

#include <chrono>
#include <optional>
#include <set>
#include <utility>

namespace {

constexpr int64_t FULL = 1000000;           // full window (-FULL, +FULL), same as INF
constexpr long long MATE_THRESHOLD = 50000;

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
const std::string POSITION_3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
const std::string POSITION_4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
const std::string ITALIAN = "r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQK2R w KQkq - 0 1";
const std::string FREE_QUEEN = "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1";
const std::string DEFENDED_PAWN = "4k3/8/2p5/3p4/8/8/8/3RK3 w - - 0 1";
const std::string KING_TAKES_KNIGHT = "4k3/8/8/8/8/8/3n4/R3K3 w - - 0 1";

const std::string MATED = "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1";
const std::string STALEMATE = "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1";
const std::string MATE_IN_1 = "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1";
const std::string MATE_IN_1_BLACK = "r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1";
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

// A SearchInfo that never runs out of time (budget of about a year).
SearchInfo noTimeLimit() {
    SearchInfo info;
    info.startTime = std::chrono::steady_clock::now();
    info.timeBudget = 365LL * 24 * 60 * 60 * 1000;
    info.stopped = false;
    info.counter = 0;
    return info;
}

long long reference(Position& position, int depth, int distance = 0) {
    SearchInfo info = noTimeLimit();
    return static_cast<long long>(negamax::negamax(position, depth, distance, info));
}

long long alphaBeta(Position& position, int depth, int64_t alpha, int64_t beta, int distance = 0) {
    SearchInfo info = noTimeLimit();
    return static_cast<long long>(AlphaBeta::alphaBeta(position, depth, distance, info, alpha, beta));
}

long long alphaBetaFull(Position& position, int depth) {
    return alphaBeta(position, depth, -FULL, FULL);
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

// Every legal root move with its negamax score (reference).
std::vector<std::pair<std::string, long long>> referenceRootScores(Position& position, int depth) {
    std::vector<std::pair<std::string, long long>> result;
    for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) continue;
        long long score = -reference(position, depth - 1, 1);
        position.undoMove(move, *undo);
        result.emplace_back(moveToString(move), score);
    }
    return result;
}

std::string listScores(const std::vector<std::pair<std::string, long long>>& scores) {
    std::string result;
    for (const auto& [move, score] : scores) result += " " + move + "=" + std::to_string(score);
    return result;
}

//  1. Same score as negamax

void checkSameScore(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long expected = reference(position, depth);
        long long actual = alphaBetaFull(position, depth);
        if (actual == expected) return pass(fullName);
        return fail(fullName, "negamax " + std::to_string(expected) + ", alphaBeta " + std::to_string(actual)
                              + "\n       fen: " + fen);
    });
}

void testSameScore() {
    for (int depth = 0; depth <= 3; depth++) checkSameScore("same as negamax (start position)", START, depth);
    for (int depth = 1; depth <= 2; depth++) checkSameScore("same as negamax (Kiwipete)", KIWIPETE, depth);
    for (int depth = 1; depth <= 4; depth++) checkSameScore("same as negamax (position 3)", POSITION_3, depth);
    for (int depth = 1; depth <= 2; depth++) checkSameScore("same as negamax (position 4, in check)", POSITION_4, depth);
    for (int depth = 1; depth <= 2; depth++) checkSameScore("same as negamax (Italian game)", ITALIAN, depth);
    for (int depth = 1; depth <= 4; depth++) checkSameScore("same as negamax (free queen)", FREE_QUEEN, depth);
    for (int depth = 1; depth <= 4; depth++) checkSameScore("same as negamax (defended pawn)", DEFENDED_PAWN, depth);
    for (int depth = 1; depth <= 4; depth++) checkSameScore("same as negamax (king takes a knight)", KING_TAKES_KNIGHT, depth);

    checkSameScore("same as negamax (checkmated)", MATED, 1);
    checkSameScore("same as negamax (checkmated)", MATED, 3);
    checkSameScore("same as negamax (stalemate)", STALEMATE, 1);
    checkSameScore("same as negamax (stalemate)", STALEMATE, 3);
    checkSameScore("same as negamax (mate in 1)", MATE_IN_1, 2);
    checkSameScore("same as negamax (mate in 1)", MATE_IN_1, 3);
    checkSameScore("same as negamax (mate in 2)", MATE_IN_2, 4);
}

//  2. Window rules

// Searches with the window [trueScore + lowOffset, trueScore + highOffset]
// and checks that the result is on the correct side.
void checkWindow(const std::string& name, const std::string& fen, int depth, int64_t lowOffset, int64_t highOffset) {
    std::string fullName = name + ", depth " + std::to_string(depth) + ", window [v"
                           + (lowOffset >= 0 ? "+" : "") + std::to_string(lowOffset) + ", v"
                           + (highOffset >= 0 ? "+" : "") + std::to_string(highOffset) + "]";
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long v = reference(position, depth);
        int64_t alpha = v + lowOffset;
        int64_t beta = v + highOffset;
        long long r = alphaBeta(position, depth, alpha, beta);

        std::string context = "true score v = " + std::to_string(v) + ", window [" + std::to_string(alpha) + ", "
                              + std::to_string(beta) + "], alphaBeta returned " + std::to_string(r)
                              + "\n       fen: " + fen;
        if (v <= alpha) {
            if (r <= alpha) return pass(fullName);
            return fail(fullName, "fail low expected (result <= alpha). " + context);
        }
        if (v >= beta) {
            if (r >= beta) return pass(fullName);
            return fail(fullName, "fail high expected (result >= beta). " + context);
        }
        if (r == v) return pass(fullName);
        return fail(fullName, "score inside the window, so the exact score was expected. " + context);
    });
}

void testWindows() {
    const std::vector<std::pair<std::string, std::string>> positions = {
        { "start position", START },
        { "Kiwipete", KIWIPETE },
        { "position 3", POSITION_3 },
        { "Italian game", ITALIAN },
        { "defended pawn", DEFENDED_PAWN },
    };
    for (const auto& [name, fen] : positions) {
        checkWindow("window around the score (" + name + ")", fen, 2, -1, 1);        // exact
        checkWindow("window below the score (" + name + ")", fen, 2, -200, -20);     // fail high
        checkWindow("window above the score (" + name + ")", fen, 2, 20, 200);       // fail low
        checkWindow("window ends at the score (" + name + ")", fen, 2, -100, 0);     // v == beta -> fail high
        checkWindow("window starts at the score (" + name + ")", fen, 2, 0, 100);    // v == alpha -> fail low
    }
    checkWindow("window below the score (position 3)", POSITION_3, 3, -300, -50);
    checkWindow("window above the score (position 3)", POSITION_3, 3, 50, 300);
}

//  3. Position unchanged

void checkUnchanged(const std::string& name, const std::string& fen, int depth, int64_t alpha, int64_t beta) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        std::string before = describe(position);
        alphaBeta(position, depth, alpha, beta);
        if (describe(position) == before) return pass(fullName);
        return fail(fullName, "the position was changed by alphaBeta (a return before undoMove?)");
    });
}

void testUnchanged() {
    checkUnchanged("position unchanged, full window (start position)", START, 3, -FULL, FULL);
    checkUnchanged("position unchanged, full window (Kiwipete)", KIWIPETE, 2, -FULL, FULL);
    checkUnchanged("position unchanged, full window (position 3)", POSITION_3, 4, -FULL, FULL);
    checkUnchanged("position unchanged, narrow window with cutoffs (start position)", START, 3, -10, 10);
    checkUnchanged("position unchanged, narrow window with cutoffs (Kiwipete)", KIWIPETE, 2, -10, 10);
    checkUnchanged("position unchanged, window far below (Kiwipete)", KIWIPETE, 2, -5000, -4000);
    checkUnchanged("position unchanged, window far above (Kiwipete)", KIWIPETE, 2, 4000, 5000);
    checkUnchanged("position unchanged, mate in 1 position", MATE_IN_1, 2, -FULL, FULL);

    std::string name = "two calls in a row give the same result (Kiwipete, depth 2)";
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, KIWIPETE)) return false;
        long long first = alphaBetaFull(position, 2);
        long long second = alphaBetaFull(position, 2);
        if (first == second) return pass(name);
        return fail(name, "first " + std::to_string(first) + ", second " + std::to_string(second));
    });
}

//  4. bestMove

// bestMove must pick a move whose negamax score equals the best negamax score.
// (When several moves are equally good, any of them is fine.)
void checkBestMove(const std::string& name, const std::string& fen, int depth,
                   std::optional<long long> minimumScore = std::nullopt) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        const std::string before = describe(position);

        SearchInfo info = noTimeLimit();
        std::optional<Move> chosen = AlphaBeta::bestMove(position, depth, info);

        std::vector<std::string> problems;
        if (describe(position) != before) problems.push_back("the position was changed by bestMove");

        auto scores = referenceRootScores(position, depth);
        long long best = -1000000000;
        for (const auto& entry : scores) best = std::max(best, entry.second);

        if (!chosen.has_value()) {
            problems.push_back("bestMove returned no move");
        } else {
            std::string move = moveToString(*chosen);
            bool found = false;
            for (const auto& [m, score] : scores) {
                if (m != move) continue;
                found = true;
                if (score != best) {
                    problems.push_back("bestMove chose " + move + " (negamax score " + std::to_string(score)
                                       + "), but the best negamax score is " + std::to_string(best));
                }
            }
            if (!found) problems.push_back("bestMove chose " + move + ", which is not a legal move");
        }
        if (minimumScore && best < *minimumScore) {
            problems.push_back("best score " + std::to_string(best) + ", expected at least "
                               + std::to_string(*minimumScore));
        }
        if (problems.empty()) return pass(fullName);
        std::string message;
        for (const std::string& p : problems) message += p + "\n       ";
        message += "negamax scores:" + listScores(scores) + "\n       fen: " + fen;
        return fail(fullName, message);
    });
}

void checkNoMove(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        SearchInfo info = noTimeLimit();
        std::optional<Move> chosen = AlphaBeta::bestMove(position, depth, info);
        if (!chosen.has_value()) return pass(fullName);
        return fail(fullName, "expected no move (there are no legal moves), but bestMove returned "
                              + moveToString(*chosen) + "\n       fen: " + fen);
    });
}

void testBestMove() {
    checkBestMove("best move (free queen)", FREE_QUEEN, 1);
    checkBestMove("best move (free queen)", FREE_QUEEN, 3);
    checkBestMove("best move (king takes a knight)", KING_TAKES_KNIGHT, 2);
    checkBestMove("best move (defended pawn)", DEFENDED_PAWN, 2);
    checkBestMove("best move (defended pawn)", DEFENDED_PAWN, 3);
    checkBestMove("best move (start position)", START, 3);
    checkBestMove("best move (Kiwipete)", KIWIPETE, 2);
    checkBestMove("best move (position 3)", POSITION_3, 3);
    checkBestMove("best move (position 4, in check)", POSITION_4, 2);
    checkBestMove("best move (Italian game)", ITALIAN, 2);

    checkBestMove("finds mate in 1 (back rank, white)", MATE_IN_1, 2, MATE_THRESHOLD);
    checkBestMove("finds mate in 1 (back rank, black)", MATE_IN_1_BLACK, 2, MATE_THRESHOLD);
    checkBestMove("finds mate in 1 with the queen", "7k/8/6K1/8/8/8/8/5Q2 w - - 0 1", 2, MATE_THRESHOLD);
    checkBestMove("finds mate in 2", MATE_IN_2, 4, MATE_THRESHOLD);

    checkNoMove("no move when checkmated", MATED, 1);
    checkNoMove("no move when checkmated", MATED, 3);
    checkNoMove("no move in stalemate", STALEMATE, 1);
    checkNoMove("no move in stalemate", STALEMATE, 3);
}

//  5. Fewer nodes

void checkFewerNodes(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        SearchInfo negamaxInfo = noTimeLimit();
        negamax::negamax(position, depth, 0, negamaxInfo);
        SearchInfo alphaBetaInfo = noTimeLimit();
        AlphaBeta::alphaBeta(position, depth, 0, alphaBetaInfo, -FULL, FULL);
        std::string counts = "negamax " + std::to_string(negamaxInfo.counter) + " nodes, alphaBeta "
                             + std::to_string(alphaBetaInfo.counter) + " nodes";
        std::cout << "       (" << counts << ")\n";
        if (alphaBetaInfo.counter < negamaxInfo.counter) return pass(fullName);
        return fail(fullName, "alphaBeta should visit fewer nodes: " + counts
                              + "\n       (are the cutoffs happening? does alphaBeta count nodes in searchInfo.counter?)");
    });
}

void testFewerNodes() {
    checkFewerNodes("fewer nodes than negamax (start position)", START, 3);
    checkFewerNodes("fewer nodes than negamax (Kiwipete)", KIWIPETE, 2);
    checkFewerNodes("fewer nodes than negamax (position 3)", POSITION_3, 4);
    checkFewerNodes("fewer nodes than negamax (Italian game)", ITALIAN, 3);
}

//  6. Time limit

void testTimeLimit() {
    std::string name = "budget 0 ms: search stops, bestMove returns no move, position unchanged (Kiwipete, depth 6)";
    runIsolated(name, [&]() -> bool {
        Position position;
        if (!load(name, position, KIWIPETE)) return false;
        std::string before = describe(position);
        SearchInfo info;
        info.startTime = std::chrono::steady_clock::now();
        info.timeBudget = 0;
        info.stopped = false;
        info.counter = 0;
        std::optional<Move> chosen = AlphaBeta::bestMove(position, 6, info);

        std::vector<std::string> problems;
        if (!info.stopped) problems.push_back("searchInfo.stopped was not set");
        if (chosen.has_value()) problems.push_back("bestMove returned " + moveToString(*chosen)
                                                   + " although the depth did not finish");
        if (describe(position) != before) problems.push_back("the position was changed (a return before undoMove?)");
        if (problems.empty()) return pass(name);
        std::string message;
        for (const std::string& p : problems) message += p + "\n       ";
        return fail(name, message);
    });
}

} // namespace

void runAlphaBetaTests() {
    testSameScore();
    testWindows();
    testUnchanged();
    testBestMove();
    testFewerNodes();
    testTimeLimit();
}