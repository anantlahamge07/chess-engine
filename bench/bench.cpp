//  Speed benchmark for the engine. Not a test: it doesn't pass or fail on
//  speed, it measures it, so you can compare before and after a change.
//
//  Build and run:
//    cmake --build build
//    ./build/bench                 3 runs per part, best time counts
//    ./build/bench --quick         1 run per part (faster, noisier)
//    ./build/bench --label v10     also append the result to bench_results.csv
//    ./build/bench --depth 7       search depth (default 6)
//
//    ./build/bench --depth-test               depth test instead (see below)
//    ./build/bench --depth-test --movetime 1000 --target 8 --label v11
//
//  Three parts:
//    1. perft:  move generation + makeMove/undoMove, in million nodes/s.
//               The node counts are checked against the reference numbers,
//               so a speedup that breaks move generation is caught at once.
//    2. search: iterative deepening (like a real game) to a fixed depth on
//               a set of positions, TT cleared before each one, in kilonodes/s.
//    3. eval:   evalSmarter calls per second, in million evals/s.
//
//  The node signature
//    The total number of search nodes is printed as the "signature". A pure
//    speedup (bitboards, fewer allocations, faster attack checks) must not
//    change it: the search makes the same decisions, only faster. If the
//    signature changes, the change also altered what the search does. That
//    is fine for search improvements (LMR, ordering), but then nodes/s alone
//    doesn't tell you if the engine got better: use fastchess for that.
//
//  Depth test (--depth-test)
//    Measures how deep the engine gets, the way it really plays: iterative
//    deepening exactly like main.cpp, stopped by the clock. Two numbers per
//    position:
//      - depth reached within --movetime ms (default 333 ms, what the engine
//        spends on its first move at 10+0.1). This is what matters in games,
//        but it moves in whole steps and flips easily near the boundary.
//        The summary shows the median over all positions (the typical
//        position) and the average (pulled up by simple endgames).
//      - time and nodes to complete --target depth (default 7). More precise:
//        a better search reaches the same depth in less time. Capped at 30 s.
//    With several runs, the depth is the median and the time the fastest run.
//    With --label NAME the summary is appended to depth_results.csv.
//
//  Tips for stable numbers
//    - Always build in Release mode.
//    - Don't run fastchess, lichess-bot or a build at the same time.
//    - Compare runs on the same machine. Differences under ~3% are noise.

#include "core/position.hpp"
#include "core/zobrist.hpp"
#include "eval/evaluate.hpp"
#include "perft/perft.hpp"
#include "search/alphabeta.hpp"
#include "search/tt.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

double secondsSince(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

struct PerftCase {
    const char* name;
    const char* fen;
    int depth;
    uint64_t expected;
};

// Standard perft positions with their reference counts.
const std::vector<PerftCase> PERFT_CASES = {
    { "start position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609 },
    { "Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603 },
    { "position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624 },
    { "position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333 },
    { "position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487 },
};

struct SearchCase {
    const char* name;
    const char* fen;
};

// A mix of openings, middlegames, tactics and endgames.
const std::vector<SearchCase> SEARCH_CASES = {
    { "start position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" },
    { "Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" },
    { "Italian game", "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3" },
    { "Queen's Gambit", "rnbqkb1r/ppp2ppp/4pn2/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4" },
    { "middlegame", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10" },
    { "position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1" },
    { "rook endgame", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" },
    { "king and pawns", "8/5k2/3p4/1p1Pp2p/pP2Pp1P/P4P1K/8/8 b - - 0 1" },
};

// Extra positions for the depth test, generated from real move sequences
// with python-chess (so they're guaranteed legal).
const std::vector<SearchCase> DEPTH_EXTRA_CASES = {
    { "Sicilian Najdorf", "rnbqkb1r/1p2pppp/p2p1n2/8/3NP3/2N5/PPP2PPP/R1BQKB1R w KQkq - 0 6" },
    { "Ruy Lopez", "r1bq1rk1/2p1bppp/p1np1n2/1p2p3/4P3/1BP2N2/PP1P1PPP/RNBQR1K1 w - - 1 9" },
    { "QGD Orthodox", "r1bq1rk1/pppnbppp/4pn2/3p2B1/2PP4/2N1PN2/PP3PPP/R2QKB1R w KQ - 3 7" },
    { "King's Indian", "r1bq1rk1/ppp2pbp/2np1np1/4p3/2PPP3/2N2N2/PP2BPPP/R1BQ1RK1 w - - 2 8" },
    { "French Winawer", "rnbqk2r/pp2nppp/4p3/2ppP3/3P4/P1P5/2P2PPP/R1BQKBNR w KQkq - 1 7" },
};

struct Options {
    int runs = 3;
    int depth = 6;
    std::string label;
    bool depthTest = false;
    int moveTime = 333;   // ms per position in the depth test
    int target = 7;       // target depth for time-to-depth
};

Options parseArgs(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--quick") {
            options.runs = 1;
        } else if (arg == "--depth" && i + 1 < argc) {
            options.depth = std::stoi(argv[++i]);
        } else if (arg == "--label" && i + 1 < argc) {
            options.label = argv[++i];
        } else if (arg == "--depth-test") {
            options.depthTest = true;
        } else if (arg == "--movetime" && i + 1 < argc) {
            options.moveTime = std::stoi(argv[++i]);
        } else if (arg == "--target" && i + 1 < argc) {
            options.target = std::stoi(argv[++i]);
        } else {
            std::cout << "unknown argument: " << arg << "\n"
                      << "usage: bench [--quick] [--depth N] [--label NAME]\n"
                      << "       bench --depth-test [--quick] [--movetime MS] [--target N] [--label NAME]\n";
            std::exit(2);
        }
    }
    return options;
}

//  1. Perft

struct PerftResult {
    uint64_t nodes = 0;
    double seconds = 0;
    bool correct = true;
};

PerftResult runPerft(int runs) {
    PerftResult total;
    std::cout << "--- perft (move generation + make/undo) ---\n";
    for (const PerftCase& c : PERFT_CASES) {
        double best = 1e18;
        uint64_t nodes = 0;
        for (int run = 0; run < runs; run++) {
            Position position;
            position.fen(c.fen);
            Clock::time_point start = Clock::now();
            nodes = perft::perft(position, c.depth);
            best = std::min(best, secondsSince(start));
        }
        bool ok = nodes == c.expected;
        if (!ok) total.correct = false;
        std::printf("  %-16s depth %d  %10llu nodes  %7.3f s  %6.2f Mnps  %s\n", c.name, c.depth,
                    static_cast<unsigned long long>(nodes), best, nodes / best / 1e6,
                    ok ? "ok" : "WRONG COUNT");
        if (!ok) {
            std::printf("  %-16s expected %llu nodes: move generation is broken!\n", "",
                        static_cast<unsigned long long>(c.expected));
        }
        total.nodes += nodes;
        total.seconds += best;
    }
    std::printf("  %-16s          %10llu nodes  %7.3f s  %6.2f Mnps\n\n", "total",
                static_cast<unsigned long long>(total.nodes), total.seconds, total.nodes / total.seconds / 1e6);
    return total;
}

//  2. Search

struct SearchResult {
    uint64_t nodes = 0;
    double seconds = 0;
};

// Iterative deepening from depth 1 to `depth`, the way main.cpp searches,
// with a time budget that never runs out.
uint64_t searchToDepth(Position& position, int depth) {
    tt.clear();
    tt.newSearch();
    SearchInfo info;
    info.startTime = Clock::now();
    info.timeBudget = 365LL * 24 * 60 * 60 * 1000;
    info.stopped = false;
    info.counter = 0;
    std::optional<Move> best;
    for (int d = 1; d <= depth; d++) {
        std::optional<Move> move = AlphaBeta::bestMove(position, d, info, best);
        if (move.has_value()) best = move;
    }
    return static_cast<uint64_t>(info.counter);
}

SearchResult runSearch(int runs, int depth) {
    SearchResult total;
    std::cout << "--- search (iterative deepening to depth " << depth << ", TT cleared per position) ---\n";
    for (const SearchCase& c : SEARCH_CASES) {
        double best = 1e18;
        uint64_t nodes = 0;
        for (int run = 0; run < runs; run++) {
            Position position;
            position.fen(c.fen);
            Clock::time_point start = Clock::now();
            nodes = searchToDepth(position, depth);
            best = std::min(best, secondsSince(start));
        }
        std::printf("  %-16s %10llu nodes  %7.3f s  %8.1f knps\n", c.name,
                    static_cast<unsigned long long>(nodes), best, nodes / best / 1e3);
        total.nodes += nodes;
        total.seconds += best;
    }
    std::printf("  %-16s %10llu nodes  %7.3f s  %8.1f knps\n\n", "total",
                static_cast<unsigned long long>(total.nodes), total.seconds, total.nodes / total.seconds / 1e3);
    return total;
}

//  3. Eval

struct EvalResult {
    uint64_t calls = 0;
    double seconds = 0;
};

EvalResult runEval(int runs) {
    std::cout << "--- eval (evalSmarter) ---\n";
    std::vector<Position> positions;
    for (const SearchCase& c : SEARCH_CASES) {
        Position position;
        position.fen(c.fen);
        positions.push_back(position);
    }
    const int rounds = 200000;
    double best = 1e18;
    long long sink = 0;  // keeps the compiler from skipping the calls
    for (int run = 0; run < runs; run++) {
        Clock::time_point start = Clock::now();
        for (int r = 0; r < rounds; r++) {
            for (const Position& position : positions) sink += evaluation::evalSmarter(position);
        }
        best = std::min(best, secondsSince(start));
    }
    EvalResult result;
    result.calls = static_cast<uint64_t>(rounds) * positions.size();
    result.seconds = best;
    std::printf("  %llu calls  %7.3f s  %6.2f M evals/s  (sum of the evals per round: %lld)\n\n",
                static_cast<unsigned long long>(result.calls), best, result.calls / best / 1e6,
                sink / (static_cast<long long>(rounds) * runs));
    return result;
}

void appendCsv(const Options& options, const PerftResult& perft, const SearchResult& search, const EvalResult& eval) {
    const char* file = "bench_results.csv";
    bool exists = std::ifstream(file).good();
    std::ofstream out(file, std::ios::app);
    if (!exists) out << "date,label,depth,perft_mnps,search_knps,search_nodes,eval_mevals\n";
    std::time_t now = std::time(nullptr);
    char date[32];
    std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M", std::localtime(&now));
    out << date << "," << options.label << "," << options.depth << ","
        << perft.nodes / perft.seconds / 1e6 << "," << search.nodes / search.seconds / 1e3 << ","
        << search.nodes << "," << eval.calls / eval.seconds / 1e6 << "\n";
    std::cout << "appended to " << file << " as \"" << options.label << "\"\n";
}

//  Depth test

struct TimedResult {
    int depth = 0;                 // last completed depth
    std::optional<Move> move;      // the move the engine would play
    double depthSeconds = -1;      // time when the target depth completed (-1: not reached)
    uint64_t depthNodes = 0;       // nodes when the target depth completed
};

// Iterative deepening exactly like main.cpp: depth 1, 2, 3, ... until the
// clock stops the search; the move from the last completed depth counts.
TimedResult searchTimed(const char* fen, int64_t budgetMs, int target) {
    Position position;
    position.fen(fen);
    tt.clear();
    tt.newSearch();
    SearchInfo info;
    info.startTime = Clock::now();
    info.timeBudget = budgetMs;
    info.stopped = false;
    info.counter = 0;
    TimedResult result;
    for (int depth = 1; depth <= 64; depth++) {
        std::optional<Move> move = AlphaBeta::bestMove(position, depth, info, result.move);
        if (info.stopped) break;
        result.move = move;
        result.depth = depth;
        if (depth == target) {
            result.depthSeconds = secondsSince(info.startTime);
            result.depthNodes = static_cast<uint64_t>(info.counter);
            if (target > 0 && budgetMs > 10000) break;   // time-to-depth run: done
        }
    }
    return result;
}

std::string moveText(const std::optional<Move>& move) {
    if (!move.has_value()) return "none";
    const char* files = "abcdefgh";
    std::string text;
    text += files[move->from.square % 8];
    text += static_cast<char>('1' + move->from.square / 8);
    text += files[move->to.square % 8];
    text += static_cast<char>('1' + move->to.square / 8);
    switch (move->promotion) {
        case PieceType::QUEEN: text += 'q'; break;
        case PieceType::ROOK: text += 'r'; break;
        case PieceType::BISHOP: text += 'b'; break;
        case PieceType::KNIGHT: text += 'n'; break;
        default: break;
    }
    return text;
}

int runDepthTest(const Options& options) {
    const int64_t capMs = 30000;
    std::vector<SearchCase> cases = SEARCH_CASES;
    cases.insert(cases.end(), DEPTH_EXTRA_CASES.begin(), DEPTH_EXTRA_CASES.end());

    std::cout << "Hercules depth test (" << options.runs << (options.runs == 1 ? " run" : " runs")
              << " per position, " << options.moveTime << " ms per position, target depth "
              << options.target << ")\n\n";
    std::printf("  %-18s %6s %7s   %12s %12s\n", "position", "depth", "move",
                ("time to d" + std::to_string(options.target)).c_str(),
                ("nodes to d" + std::to_string(options.target)).c_str());

    double depthSum = 0;
    std::vector<int> allDepths;
    double totalSeconds = 0;
    uint64_t totalNodes = 0;
    int reachedAll = 0;
    for (const SearchCase& c : cases) {
        std::vector<int> depths;
        std::optional<Move> move;
        double bestSeconds = 1e18;
        uint64_t nodes = 0;
        bool reached = false;
        for (int run = 0; run < options.runs; run++) {
            TimedResult timed = searchTimed(c.fen, options.moveTime, -1);
            depths.push_back(timed.depth);
            move = timed.move;
            TimedResult toDepth = searchTimed(c.fen, capMs, options.target);
            if (toDepth.depthSeconds >= 0 && toDepth.depthSeconds < bestSeconds) {
                bestSeconds = toDepth.depthSeconds;
                nodes = toDepth.depthNodes;
                reached = true;
            }
        }
        std::sort(depths.begin(), depths.end());
        int depth = depths[depths.size() / 2];
        depthSum += depth;
        allDepths.push_back(depth);
        if (reached) {
            totalSeconds += bestSeconds;
            totalNodes += nodes;
            reachedAll++;
            std::printf("  %-18s %6d %7s   %10.3f s %12llu\n", c.name, depth, moveText(move).c_str(),
                        bestSeconds, static_cast<unsigned long long>(nodes));
        } else {
            std::printf("  %-18s %6d %7s   %12s %12s\n", c.name, depth, moveText(move).c_str(), "> 30 s", "-");
        }
    }

    double averageDepth = depthSum / cases.size();
    std::sort(allDepths.begin(), allDepths.end());
    int medianDepth = allDepths[allDepths.size() / 2];
    std::cout << "\n=== summary ===\n";
    // The median is the typical position; the average is pulled up by simple
    // endgames that reach very high depths.
    std::printf("  median depth in %d ms:  %d   (average %.2f)\n", options.moveTime, medianDepth, averageDepth);
    if (reachedAll == static_cast<int>(cases.size())) {
        std::printf("  total time to depth %d:  %.3f s  (%llu nodes)\n", options.target, totalSeconds,
                    static_cast<unsigned long long>(totalNodes));
    } else {
        std::printf("  depth %d not reached within 30 s in %d of %zu positions\n", options.target,
                    static_cast<int>(cases.size()) - reachedAll, cases.size());
    }

    if (!options.label.empty()) {
        const char* file = "depth_results.csv";
        bool exists = std::ifstream(file).good();
        std::ofstream out(file, std::ios::app);
        if (!exists) out << "date,label,movetime_ms,median_depth,average_depth,target,time_to_target_s,nodes_to_target\n";
        std::time_t now = std::time(nullptr);
        char date[32];
        std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M", std::localtime(&now));
        out << date << "," << options.label << "," << options.moveTime << "," << medianDepth << ","
            << averageDepth << "," << options.target << ",";
        if (reachedAll == static_cast<int>(cases.size())) out << totalSeconds << "," << totalNodes << "\n";
        else out << ",\n";
        std::cout << "appended to " << file << " as \"" << options.label << "\"\n";
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    Options options = parseArgs(argc, argv);
    Zobrist::init();
    tt.resize(64);
    AlphaBeta::computeLogValues(); // fillup the log values
    if (options.depthTest) return runDepthTest(options);

    std::cout << "Hercules benchmark (" << options.runs << (options.runs == 1 ? " run" : " runs")
              << " per part, best time counts)\n\n";

    PerftResult perft = runPerft(options.runs);
    SearchResult search = runSearch(options.runs, options.depth);
    EvalResult eval = runEval(options.runs);

    std::cout << "=== summary ===\n";
    std::printf("  perft   %8.2f Mnps%s\n", perft.nodes / perft.seconds / 1e6,
                perft.correct ? "" : "   (WRONG perft counts, see above!)");
    std::printf("  search  %8.1f knps\n", search.nodes / search.seconds / 1e3);
    std::printf("  eval    %8.2f M evals/s\n", eval.calls / eval.seconds / 1e6);
    std::printf("  signature (search nodes at depth %d): %llu\n", options.depth,
                static_cast<unsigned long long>(search.nodes));

    if (!options.label.empty()) appendCsv(options, perft, search, eval);
    return perft.correct ? 0 : 1;
}