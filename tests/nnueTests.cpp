//  NNUE tests  (include/eval/nnue.hpp)
//
//  Groups:
//    1. calculateIndex: known values for both perspectives
//    2. init: the starting position is mirrored, so both accumulators are equal
//    3. update: after every kind of move the updated accumulators must be
//       exactly the same as accumulators built from scratch with init
//    4. forward_avx returns exactly the same score as forward
//    5. scores: a mirrored position has the same score, and being a queen up
//       is good for the side that has it
//    6. weightLoader: accepts the net, rejects missing files and wrong sizes
//
//  Groups 3 to 5 need a loaded net (testMain.cpp loads it): with all weights
//  at zero they would pass even if the code was wrong. Group 5 checks that.

#include "test_helpers.hpp"
#include "eval/nnue.hpp"

#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <random>

namespace {

const std::string START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
const std::string POSITION_3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
const std::string POSITION_4 = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
const std::string ITALIAN = "r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQK2R w KQkq - 0 1";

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

void fromScratch(NNUE& nnue, const Position& position, AccumulatorPair& acc) {
    nnue.init(acc.white, position, Color::WHITE);
    nnue.init(acc.black, position, Color::BLACK);
}

bool sameValues(const Accumulator& a, const Accumulator& b) {
    return std::memcmp(a.values, b.values, sizeof(a.values)) == 0;
}

int32_t score(NNUE& nnue, const Position& position) {
    static AccumulatorPair acc;
    fromScratch(nnue, position, acc);
    return position.getSideToMove() == Color::WHITE ? nnue.forward(acc.white, acc.black)
                                                    : nnue.forward(acc.black, acc.white);
}

// The same position with the colors swapped and the board flipped vertically.
std::string mirrorFen(const std::string& fen) {
    const size_t space = fen.find(' ');
    std::vector<std::string> ranks(1);
    for (char c : fen.substr(0, space)) {
        if (c == '/') ranks.emplace_back();
        else if (std::isupper(static_cast<unsigned char>(c))) ranks.back() += static_cast<char>(std::tolower(c));
        else ranks.back() += static_cast<char>(std::toupper(c));
    }
    std::string result;
    for (size_t i = ranks.size(); i-- > 0;) result += ranks[i] + (i ? "/" : "");
    // castling rights don't matter for the net, so they are left out
    return result + (fen[space + 1] == 'w' ? " b" : " w") + " - - 0 1";
}

//  1. calculateIndex

void checkIndex(const std::string& name, const std::string& square, PieceType type, Color color,
                Color perspective, int expected) {
    runIsolated(name, [&]() -> bool {
        NNUE nnue;
        int actual = nnue.calculateIndex(sq(square), type, static_cast<int>(color), perspective);
        if (actual == expected) return pass(name);
        return fail(name, "expected " + std::to_string(expected) + ", got " + std::to_string(actual));
    });
}

void testIndex() {
    checkIndex("index: black knight f6, white's view", "f6", PieceType::KNIGHT, Color::BLACK, Color::WHITE, 493);
    checkIndex("index: black knight f6, black's view", "f6", PieceType::KNIGHT, Color::BLACK, Color::BLACK, 85);
    checkIndex("index: white knight f3, white's view", "f3", PieceType::KNIGHT, Color::WHITE, Color::WHITE, 85);
    checkIndex("index: white knight f3, black's view", "f3", PieceType::KNIGHT, Color::WHITE, Color::BLACK, 493);
    checkIndex("index: own pawn a1 is the lowest index", "a1", PieceType::PAWN, Color::WHITE, Color::WHITE, 0);
    checkIndex("index: enemy king h8 is the highest index", "h8", PieceType::KING, Color::BLACK, Color::WHITE, 767);
}

//  2. init

void testInit() {
    std::string equalName = "init: both accumulators are equal in the starting position";
    runIsolated(equalName, [&]() -> bool {
        NNUE nnue;
        Position position;
        if (!load(equalName, position, START)) return false;
        AccumulatorPair acc;
        fromScratch(nnue, position, acc);
        if (sameValues(acc.white, acc.black)) return pass(equalName);
        return fail(equalName, "they differ, although the position is mirrored");
    });

    std::string differentName = "init: the accumulators differ after 1. e4";
    runIsolated(differentName, [&]() -> bool {
        NNUE nnue;
        Position position;
        if (!load(differentName, position, "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1")) return false;
        AccumulatorPair acc;
        fromScratch(nnue, position, acc);
        if (!sameValues(acc.white, acc.black)) return pass(differentName);
        return fail(differentName, "they are equal (is the perspective used? is the net loaded?)");
    });

    std::string overwriteName = "init: old values are overwritten";
    runIsolated(overwriteName, [&]() -> bool {
        NNUE nnue;
        Position first, second;
        if (!load(overwriteName, first, KIWIPETE) || !load(overwriteName, second, ITALIAN)) return false;
        AccumulatorPair used, fresh;
        fromScratch(nnue, first, used);
        fromScratch(nnue, second, used);
        fromScratch(nnue, second, fresh);
        if (sameValues(used.white, fresh.white) && sameValues(used.black, fresh.black)) return pass(overwriteName);
        return fail(overwriteName, "values of the previous position are still in there");
    });
}

//  3. update

std::string kindOfMove(const Move& move, const Piece& captured) {
    switch (move.moveFlags) {
        case MoveFlags::EN_PASSANT: return "en passant";
        case MoveFlags::PROMOTION: return captured.type == PieceType::NONE ? "promotion" : "promotion with capture";
        case MoveFlags::CASTLE: return "castling";
        case MoveFlags::NONE: return captured.type == PieceType::NONE ? "normal move" : "capture";
        default: return "double pawn push";
    }
}

struct Count {
    long correct = 0;
    long wrong = 0;
    std::string example; // the first wrong move
};

// Plays every legal move up to `depth` and compares update with init.
void walk(NNUE& nnue, Position& position, int depth, const AccumulatorPair& before, std::map<std::string, Count>& counts) {
    if (depth == 0) return;
    for (const Move& move : MoveGenerator::pseudoSafeMoves(position)) {
        const Piece movingPiece = position.getBoard().retrievePiece(move.from);
        std::optional<UndoInfo> undo = position.makeMove(move);
        if (!undo.has_value()) continue;
        AccumulatorPair updated, expected;
        nnue.update(before, updated, move, movingPiece, undo->piece);
        fromScratch(nnue, position, expected);
        Count& count = counts[kindOfMove(move, undo->piece)];
        if (sameValues(updated.white, expected.white) && sameValues(updated.black, expected.black)) {
            count.correct++;
        } else {
            if (count.wrong == 0) count.example = moveToString(move);
            count.wrong++;
        }
        walk(nnue, position, depth - 1, expected, counts);
        position.undoMove(move, *undo);
    }
}

void testUpdate() {
    for (const std::string kind : { "normal move", "capture", "double pawn push", "en passant", "castling",
                                    "promotion", "promotion with capture" }) {
        std::string name = "update = init (" + kind + ")";
        runIsolated(name, [&]() -> bool {
            NNUE nnue;
            std::map<std::string, Count> counts;
            const std::vector<std::pair<std::string, int>> positions = {
                { KIWIPETE, 2 }, { POSITION_3, 3 }, { POSITION_4, 2 }, { mirrorFen(POSITION_4), 2 },
                { "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3", 1 },
                { "rnbqkbnr/pppp1ppp/8/8/3pP3/8/PPP2PPP/RNBQKBNR b KQkq e3 0 3", 1 },
                { "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1", 1 },
            };
            for (const auto& [fen, depth] : positions) {
                Position position;
                if (!load(name, position, fen)) return false;
                AccumulatorPair root;
                fromScratch(nnue, position, root);
                walk(nnue, position, depth, root, counts);
            }
            const Count& count = counts[kind];
            if (count.correct + count.wrong == 0) return fail(name, "no such move was played, the test checks nothing");
            if (count.wrong == 0) return pass(name + ", " + std::to_string(count.correct) + " moves");
            return fail(name, std::to_string(count.wrong) + " of " + std::to_string(count.correct + count.wrong)
                              + " moves differ, for example " + count.example);
        }, 20);
    }
}

//  4. forward_avx

void testAvx() {
    std::string name = "forward_avx = forward (random games)";
    runIsolated(name, [&]() -> bool {
        NNUE nnue;
        std::mt19937 random(1);
        AccumulatorPair acc;
        long compared = 0;
        for (int game = 0; game < 50; game++) {
            Position position;
            if (!load(name, position, START)) return false;
            for (int ply = 0; ply < 80; ply++) {
                std::vector<Move> moves = MoveGenerator::pseudoSafeMoves(position);
                if (moves.empty()) break;
                if (!position.makeMove(moves[random() % moves.size()]).has_value()) continue;
                fromScratch(nnue, position, acc);
                const std::pair<const Accumulator*, const Accumulator*> orders[2] = {
                    { &acc.white, &acc.black }, { &acc.black, &acc.white } };
                for (const auto& [first, second] : orders) {
                    int32_t plain = nnue.forward(*first, *second);
                    int32_t avx = nnue.forward_avx(*first, *second);
                    if (plain != avx) {
                        return fail(name, "forward " + std::to_string(plain) + ", forward_avx " + std::to_string(avx));
                    }
                    compared++;
                }
            }
        }
        return pass(name + ", " + std::to_string(compared) + " scores");
    }, 20);
}

//  5. Scores

void checkMirrored(const std::string& name, const std::string& fen) {
    runIsolated(name, [&]() -> bool {
        NNUE nnue;
        Position position, mirrored;
        if (!load(name, position, fen) || !load(name, mirrored, mirrorFen(fen))) return false;
        int32_t a = score(nnue, position);
        int32_t b = score(nnue, mirrored);
        if (a == b) return pass(name);
        return fail(name, "score " + std::to_string(a) + ", mirrored " + std::to_string(b));
    });
}

void checkSign(const std::string& name, const std::string& fen, bool positive) {
    runIsolated(name, [&]() -> bool {
        NNUE nnue;
        Position position;
        if (!load(name, position, fen)) return false;
        int32_t s = score(nnue, position);
        if (positive ? s > 300 : s < -300) return pass(name + ", score " + std::to_string(s));
        return fail(name, "score " + std::to_string(s) + ", expected " + (positive ? "more than 300" : "less than -300")
                          + " (0 means the net is not loaded)");
    });
}

void testScores() {
    checkMirrored("mirrored position, same score (Kiwipete)", KIWIPETE);
    checkMirrored("mirrored position, same score (position 3)", POSITION_3);
    checkMirrored("mirrored position, same score (position 4)", POSITION_4);
    checkMirrored("mirrored position, same score (Italian game)", ITALIAN);
    checkSign("a queen up is good (white to move)", "4k3/8/8/8/8/8/8/Q3K3 w - - 0 1", true);
    checkSign("a queen down is bad (black to move)", "4k3/8/8/8/8/8/8/Q3K3 b - - 0 1", false);
}

//  6. weightLoader  (every test runs in its own process, so the net that the
//     other tests use is not touched)

void checkLoader(const std::string& name, long sizeChange, bool expected) {
    runIsolated(name, [&]() -> bool {
        std::ifstream original(NET_FILE, std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(original)), std::istreambuf_iterator<char>());
        if (bytes.empty()) return fail(name, "could not read " + NET_FILE);
        bytes.resize(static_cast<size_t>(static_cast<long>(bytes.size()) + sizeChange));
        const std::filesystem::path path = std::filesystem::temp_directory_path()
                                           / ("nnue_test_" + std::to_string(getpid()) + ".bin");
        std::ofstream(path, std::ios::binary) << bytes;
        NNUE nnue;
        bool actual = nnue.weightLoader(path);
        std::filesystem::remove(path);
        if (actual == expected) return pass(name);
        return fail(name, std::string("weightLoader returned ") + (actual ? "true" : "false"));
    });
}

void testLoader() {
    checkLoader("weightLoader accepts the net", 0, true);
    checkLoader("weightLoader rejects a file that is too short", -1000, false);
    checkLoader("weightLoader rejects a file that is too long", 1000, false);
    std::string name = "weightLoader rejects a missing file";
    runIsolated(name, [&]() -> bool {
        NNUE nnue;
        if (!nnue.weightLoader(std::string(NET_DIR) + "/does_not_exist.bin")) return pass(name);
        return fail(name, "weightLoader returned true");
    });
}

} // namespace

void runNnueTests() {
    testIndex();
    testInit();
    testUpdate();
    testAvx();
    testScores();
    testLoader();
}