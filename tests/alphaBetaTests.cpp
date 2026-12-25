//  Alpha-beta tests  (include/search/alphabeta.hpp)
//
//  Expected signatures:
//    int64_t AlphaBeta::alphaBeta(Position&, int depth, int distance,
//                                 SearchInfo&, int64_t alpha, int64_t beta)
//    std::optional<Move> AlphaBeta::bestMove(Position&, int depth, SearchInfo&)
//
//  alphaBeta is more than plain alpha-beta by now: it has quiescence search,
//  repetition detection, a transposition table, PVS and null-move pruning.
//  The reference in this file (referenceSearch) is a plain full-width
//  search with the same rules but none of the pruning:
//    - the evaluation is the net, but calculated from scratch for every
//      position (NNUE::init + the plain NNUE::forward). The search uses
//      NNUE::update + NNUE::forward_avx, so a mistake in either of them
//      makes the scores differ too.
//    - depth 0: quiescence = max(stand pat, every capture), no mate check
//      (computed with textbook alpha-beta, which is exact with a full window)
//    - a position that already occurred on the line scores 0
//    - no legal moves: mate score or 0 (stalemate)
//  Up to depth 3 alphaBeta must return exactly the reference score:
//  null-move pruning only starts at nodes with depth >= 3 that are not PV
//  nodes, which never happens in a depth-3 search with a wide window, and
//  PVS and the TT never change the result. From depth 4 on, null-move
//  pruning may change scores slightly, so deeper searches are only checked
//  for mates, best moves and an unchanged position (group 7).
//
//  The transposition table is cleared before every search, so one search
//  can't reuse the results of another.
//
//  Groups:
//    1. same score as the reference with the full window (-INF, +INF)
//    2. window rules: with a narrow window the result may only be a bound,
//       but it must be on the correct side
//         true score <= alpha  ->  result <= alpha   (fail low)
//         true score >= beta   ->  result >= beta    (fail high)
//         in between           ->  result == true score
//       (holds for fail-hard and fail-soft alike)
//    3. the position is unchanged afterwards, also with narrow windows where
//       cutoffs happen (catches a return before undoMove)
//    4. bestMove: plays a move with the best reference score, finds mates,
//       returns no move when there is none
//    5. alpha-beta visits fewer nodes than negamax
//    6. time limit: with a budget of 0 ms the search stops, bestMove returns
//       no move and the position is unchanged
//    7. deeper searches (depth 4-5, null-move pruning active): mates and
//       free pieces are still found, the position (including the hash and
//       the hash history) is unchanged, also with a zero window at the root;
//       and no accumulator is read before it was written (null move copy)
//
//  Searches in groups 1-5 get an unlimited time budget, so time management
//  never interferes with the results.

#include "test_helpers.hpp"
#include "search/alphabeta.hpp"
#include "search/negamax.hpp"
#include "search/tt.hpp"
#include "eval/nnue.hpp"
#include <algorithm>

#include <chrono>
#include <optional>
#include <set>
#include <tuple>
#include <utility>

namespace {

constexpr int64_t FULL = 1000000;           // full window (-FULL, +FULL), same as INF
constexpr long long MATE_THRESHOLD = 50000;
// The reference calculates every score from scratch, which is slow on purpose,
// so the tests that use it get more time than the default of 2 seconds.
constexpr unsigned REFERENCE_SECONDS = 60;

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

// The net's score for the side to move, calculated from scratch.
long long evaluateFromScratch(const Position& position) {
    static NNUE nnue;
    static AccumulatorPair acc;
    nnue.init(acc.white, position, Color::WHITE);
    nnue.init(acc.black, position, Color::BLACK);
    return position.getSideToMove() == Color::WHITE ? nnue.forward(acc.white, acc.black)
                                                    : nnue.forward(acc.black, acc.white);
}

// bestMove fills the first accumulators itself. alphaBeta expects them to be
// there already, so the tests that call alphaBeta directly have to do it.
void prepareAccumulators(const Position& position, SearchInfo& info, int distance) {
    NNUE nnue;
    nnue.init(info.stack[distance].white, position, Color::WHITE);
    nnue.init(info.stack[distance].black, position, Color::BLACK);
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

bool isCapture(const Position& position, const Move& move) {
    return move.moveFlags == MoveFlags::EN_PASSANT || position.getBoard().is_occupied(move.to);
}

int pieceValue(PieceType type) {
    switch (type) {
        case PieceType::PAWN: return 1;
        case PieceType::KNIGHT: case PieceType::BISHOP: return 3;
        case PieceType::ROOK: return 5;
        case PieceType::QUEEN: return 9;
        default: return 0;
    }
}

// The captures, most valuable victim first (cheapest attacker first among
// equal victims). Only for speed: the reference's result doesn't depend on
// the order.
std::vector<Move> orderedCaptures(Position& position) {
    std::vector<std::pair<int, Move>> scored;
    for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
        if (!isCapture(position, move)) continue;
        int victim = move.moveFlags == MoveFlags::EN_PASSANT
                         ? 1 : pieceValue(position.getBoard().retrievePiece(move.to).type);
        int attacker = pieceValue(position.getBoard().retrievePiece(move.from).type);
        scored.push_back({ victim * 10 - attacker, move });
    }
    std::stable_sort(scored.begin(), scored.end(),
                     [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<Move> result;
    for (const auto& entry : scored) result.push_back(entry.second);
    return result;
}

// Quiescence: the side to move may stand pat or make any capture (en passant
// and capturing promotions included). Written as textbook fail-soft
// alpha-beta, because a full-width capture search explodes in tactical
// positions; with the full window it still returns the exact value.
long long referenceQuiescence(Position& position, long long alpha, long long beta) {
    long long best = evaluateFromScratch(position);
    if (best >= beta) return best;
    if (best > alpha) alpha = best;
    for (const Move& move : orderedCaptures(position)) {
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) continue;
        long long score = -referenceQuiescence(position, -beta, -alpha);
        position.undoMove(move, *undo);
        if (score > best) best = score;
        if (score >= beta) return best;
        if (score > alpha) alpha = score;
    }
    return best;
}

bool isRepetition(const Position& position) {
    const std::vector<uint64_t>& history = position.getHashHistory();
    if (history.empty()) return false;
    return std::find(history.begin(), history.end() - 1, position.getHash()) != history.end() - 1;
}

// Full-width search with the same rules as alphaBeta, but no pruning.
long long referenceSearch(Position& position, int depth, int distance) {
    if (depth == 0) return referenceQuiescence(position, -1000000000, 1000000000);
    if (isRepetition(position)) return 0;
    std::vector<Move> moves = MoveGenerator::pseudoSafeMoves(position);
    if (moves.empty()) return position.isInCheck() ? -(AlphaBeta::MATE - distance) : 0;
    long long best = -1000000000;
    for (const Move& move : moves) {
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) continue;
        best = std::max(best, -referenceSearch(position, depth - 1, distance + 1));
        position.undoMove(move, *undo);
    }
    return best;
}

long long reference(Position& position, int depth, int distance = 0) {
    return referenceSearch(position, depth, distance);
}

long long alphaBeta(Position& position, int depth, int64_t alpha, int64_t beta, int distance = 0) {
    tt.clear();
    SearchInfo info = noTimeLimit();
    prepareAccumulators(position, info, distance);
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
    result += " hash " + std::to_string(position.getHash());
    result += " history";
    for (uint64_t h : position.getHashHistory()) result += " " + std::to_string(h);
    return result;
}

// Every legal root move with its reference score.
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

//  1. Same score as the reference

void checkSameScore(const std::string& name, const std::string& fen, int depth,
                    unsigned seconds = REFERENCE_SECONDS) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long expected = reference(position, depth);
        long long actual = alphaBetaFull(position, depth);
        if (actual == expected) return pass(fullName);
        return fail(fullName, "reference " + std::to_string(expected) + ", alphaBeta " + std::to_string(actual)
                              + "\n       fen: " + fen);
    }, seconds);
}

void testSameScore() {
    for (int depth = 0; depth <= 3; depth++) checkSameScore("same as reference (start position)", START, depth);
    checkSameScore("same as reference (Kiwipete)", KIWIPETE, 1);
    for (int depth = 1; depth <= 3; depth++) checkSameScore("same as reference (position 3)", POSITION_3, depth);
    checkSameScore("same as reference (position 4, in check)", POSITION_4, 1);
    checkSameScore("same as reference (position 4, in check)", POSITION_4, 2);
    for (int depth = 1; depth <= 2; depth++) checkSameScore("same as reference (Italian game)", ITALIAN, depth);
    for (int depth = 1; depth <= 3; depth++) checkSameScore("same as reference (free queen)", FREE_QUEEN, depth);
    for (int depth = 1; depth <= 3; depth++) checkSameScore("same as reference (defended pawn)", DEFENDED_PAWN, depth);
    for (int depth = 1; depth <= 3; depth++) checkSameScore("same as reference (king takes a knight)", KING_TAKES_KNIGHT, depth);
    checkSameScore("same as reference (checkmated)", MATED, 1);
    checkSameScore("same as reference (checkmated)", MATED, 3);
    checkSameScore("same as reference (stalemate)", STALEMATE, 1);
    checkSameScore("same as reference (stalemate)", STALEMATE, 3);
    checkSameScore("same as reference (mate in 1)", MATE_IN_1, 2);
    checkSameScore("same as reference (mate in 1)", MATE_IN_1, 3);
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
    }, REFERENCE_SECONDS);
}

void testWindows() {
    // Kiwipete at depth 1: at depth 2 the reference alone takes several seconds
    const std::vector<std::tuple<std::string, std::string, int>> positions = {
        { "start position", START, 2 },
        { "Kiwipete", KIWIPETE, 1 },
        { "position 3", POSITION_3, 2 },
        { "Italian game", ITALIAN, 2 },
        { "defended pawn", DEFENDED_PAWN, 2 },
    };
    for (const auto& [name, fen, depth] : positions) {
        checkWindow("window around the score (" + name + ")", fen, depth, -1, 1);        // exact
        checkWindow("window below the score (" + name + ")", fen, depth, -200, -20);     // fail high
        checkWindow("window above the score (" + name + ")", fen, depth, 20, 200);       // fail low
        checkWindow("window ends at the score (" + name + ")", fen, depth, -100, 0);     // v == beta -> fail high
        checkWindow("window starts at the score (" + name + ")", fen, depth, 0, 100);    // v == alpha -> fail low
    }
    checkWindow("window below the score (position 3)", POSITION_3, 3, -300, -50);
    checkWindow("window above the score (position 3)", POSITION_3, 3, 50, 300);
}

//  3. Position unchanged

void checkUnchanged(const std::string& name, const std::string& fen, int depth, int64_t alpha, int64_t beta,
                    unsigned seconds = 2) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        std::string before = describe(position);
        alphaBeta(position, depth, alpha, beta);
        if (describe(position) == before) return pass(fullName);
        return fail(fullName, "the position was changed by alphaBeta (a return before undoMove?)");
    }, seconds);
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

// bestMove must pick a move whose reference score equals the best reference score.
// (When several moves are equally good, any of them is fine.)
void checkBestMove(const std::string& name, const std::string& fen, int depth,
                   std::optional<long long> minimumScore = std::nullopt,
                   unsigned seconds = REFERENCE_SECONDS) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        const std::string before = describe(position);

        tt.clear();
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
                    problems.push_back("bestMove chose " + move + " (reference score " + std::to_string(score)
                                       + "), but the best reference score is " + std::to_string(best));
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
        message += "reference scores:" + listScores(scores) + "\n       fen: " + fen;
        return fail(fullName, message);
    }, seconds);
}

void checkNoMove(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        tt.clear();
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
    checkBestMove("best move (Kiwipete)", KIWIPETE, 1);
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
        tt.clear();
        SearchInfo alphaBetaInfo = noTimeLimit();
        prepareAccumulators(position, alphaBetaInfo, 0);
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
        tt.clear();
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

//  7. Deeper searches (null-move pruning active)

// bestMove at a depth where null-move pruning is active: the move must be one
// of `allowed`, and the position (with hash and history) must be unchanged.
void checkDeepBestMove(const std::string& name, const std::string& fen, int depth,
                       const std::set<std::string>& allowed) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        const std::string before = describe(position);
        tt.clear();
        SearchInfo info = noTimeLimit();
        std::optional<Move> chosen = AlphaBeta::bestMove(position, depth, info);
        std::vector<std::string> problems;
        if (describe(position) != before) problems.push_back("the position (or its hash/history) was changed by bestMove");
        if (!chosen.has_value()) {
            problems.push_back("bestMove returned no move");
        } else if (!allowed.count(moveToString(*chosen))) {
            std::string expected;
            for (const std::string& m : allowed) expected += " " + m;
            problems.push_back("bestMove chose " + moveToString(*chosen) + ", expected one of:" + expected);
        }
        if (problems.empty()) return pass(fullName);
        std::string message;
        for (const std::string& p : problems) message += p + "\n       ";
        return fail(fullName, message + "fen: " + fen);
    }, 20);
}

// alphaBeta at a depth where null-move pruning is active must still find the mate.
void checkDeepMate(const std::string& name, const std::string& fen, int depth) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long score = alphaBetaFull(position, depth);
        if (score >= MATE_THRESHOLD) return pass(fullName);
        return fail(fullName, "score " + std::to_string(score) + ", expected a mate score (at least "
                              + std::to_string(MATE_THRESHOLD) + ")\n       fen: " + fen);
    }, 20);
}

// Every stack entry has to be written before the search reads it. So it must not
// matter what is in the other entries beforehand: the score and the number of
// nodes have to be the same with zeros and with garbage in them. This catches a
// missing update after makeMove or a missing copy after makeNullMove.
void checkStackIsWrittenFirst(const std::string& name, const std::string& fen, int depth, int64_t alpha, int64_t beta) {
    std::string fullName = name + ", depth " + std::to_string(depth);
    runIsolated(fullName, [&]() -> bool {
        Position position;
        if (!load(fullName, position, fen)) return false;
        long long scores[2];
        long long nodes[2];
        for (int run = 0; run < 2; run++) {
            tt.clear();
            SearchInfo info = noTimeLimit();
            for (AccumulatorPair& pair : info.stack) {
                std::fill(std::begin(pair.white.values), std::end(pair.white.values), run == 0 ? 0 : 200);
                std::fill(std::begin(pair.black.values), std::end(pair.black.values), run == 0 ? 0 : 50);
            }
            prepareAccumulators(position, info, 0);
            scores[run] = AlphaBeta::alphaBeta(position, depth, 0, info, alpha, beta);
            nodes[run] = info.counter;
        }
        if (scores[0] == scores[1] && nodes[0] == nodes[1]) return pass(fullName);
        return fail(fullName, "the search read an accumulator that was not written before: score "
                              + std::to_string(scores[0]) + " and " + std::to_string(scores[1]) + ", nodes "
                              + std::to_string(nodes[0]) + " and " + std::to_string(nodes[1]));
    }, 20);
}

void testDeeperSearches() {
    checkDeepMate("finds mate in 1 with null-move pruning", MATE_IN_1, 5);
    checkDeepMate("finds mate in 2 with null-move pruning", MATE_IN_2, 4);
    checkDeepMate("finds mate in 2 with null-move pruning", MATE_IN_2, 5);

    checkDeepBestMove("plays mate in 1 (back rank, white)", MATE_IN_1, 5, { "a1a8" });
    checkDeepBestMove("plays mate in 1 (back rank, black)", MATE_IN_1_BLACK, 5, { "a8a1" });
    checkDeepBestMove("starts mate in 2", MATE_IN_2, 5, { "c6c7", "c6b6" });
    checkDeepBestMove("takes a free queen", FREE_QUEEN, 5, { "d1d5" });
    checkDeepBestMove("king takes a free knight", KING_TAKES_KNIGHT, 5, { "e1d2" });

    checkStackIsWrittenFirst("accumulators written before they are read (start position)", START, 5, -1, 0);
    checkStackIsWrittenFirst("accumulators written before they are read (Kiwipete)", KIWIPETE, 4, -1000, -999);
    checkStackIsWrittenFirst("accumulators written before they are read (Italian game)", ITALIAN, 5, -FULL, FULL);

    // A zero window at the root lets null-move pruning run at the root itself.
    checkUnchanged("position unchanged, zero window at the root (start position)", START, 5, -1, 0, 20);
    checkUnchanged("position unchanged, zero window at the root (Kiwipete)", KIWIPETE, 4, -1, 0, 20);
    checkUnchanged("position unchanged, full window (Italian game)", ITALIAN, 5, -FULL, FULL, 20);
    checkUnchanged("position unchanged, zero window, en passant square set",
                   "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3", 4, -1, 0, 20);
}

} // namespace

void runAlphaBetaTests() {
    testSameScore();
    testWindows();
    testUnchanged();
    testBestMove();
    testFewerNodes();
    testTimeLimit();
    testDeeperSearches();
}