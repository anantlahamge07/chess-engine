#pragma once
#include <cstdint>
#include "types.hpp"

struct Entry {
    uint64_t key; // the full hashes
    uint64_t score; // the search result
    Move bestMove; // the best move found here
    int8_t depth; // how deep this position was searched
    // What kind of score it is
    // EXACT: the score is exact, the search ended between alpha and beta
    // LOWER: a beta cutoff happened, so the real score is atleast this
    // UPPER: no move beat alpha, so the real score is at most this
    uint8_t flag;
    uint8_t generation;
};

enum class ScoreFlags: uint8_t {
    EXACT,
    UPPER,
    LOWER
};

class Table {

    private:

        std::vector<Entry> entries;

    public:
        void resize(int megabytes);
        void clear();
        void newSearch();
        Entry* probe(uint64_t key);
        void store(uint64_t key, uint64_t score, Move move, int8_t depth, uint8_t flag);
};

inline Table tt;