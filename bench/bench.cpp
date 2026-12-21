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

struct Options {
    int runs = 3;
    int depth = 6;
    std::string label;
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
        } else {
            std::cout << "unknown argument: " << arg << "\n"
                      << "usage: bench [--quick] [--depth N] [--label NAME]\n";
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

} // namespace

int main(int argc, char** argv) {
    Options options = parseArgs(argc, argv);
    Zobrist::init();
    tt.resize(64);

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