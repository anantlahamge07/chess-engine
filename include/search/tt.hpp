#pragma once
#include <cstdint>
#include "../core/types.hpp"
#include <vector>
enum class ScoreFlags: uint8_t {
    EXACT,
    UPPER,
    LOWER
};

struct Entry {
    uint64_t key; // the full hashes
    int32_t score; // the search result
    Move bestMove; // the best move found here
    int8_t depth; // how deep this position was searched
    // What kind of score it is
    // EXACT: the score is exact, the search ended between alpha and beta
    // LOWER: a beta cutoff happened, so the real score is atleast this
    // UPPER: no move beat alpha, so the real score is at most this
    ScoreFlags flag;
    uint8_t generation;
};


class Table {

    private:

        uint8_t generation;
        std::vector<Entry> entries;

    public:
        void resize(int megabytes);
        void clear();
        void newSearch();
        Entry* probe(uint64_t key);
        void store(uint64_t key, int32_t score, Move move, int8_t depth, ScoreFlags flag);
        uint64_t scoreToTT(int64_t score, int distance);
        uint64_t ttToScore(int64_t score, int distance);
};

inline Table tt;