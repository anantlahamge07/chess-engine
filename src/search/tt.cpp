#include "../../include/search/tt.hpp"
#include "../../include/search/alphabeta.hpp"
#include <bit> // for std::bit_floor
#include <algorithm>


void Table::resize(int megabytes) {
    size_t noOfEntries = ((size_t)megabytes * 1024 * 1024) / sizeof(Entry);
    size_t size = std::bit_floor(noOfEntries);
    this->entries.resize(size, Entry{});
    Table::clear();
}

void Table::clear() {
    std::fill(this->entries.begin(), this->entries.end(), Entry{});
}
void Table::newSearch() {
    this->generation++;
}
Entry* Table::probe(uint64_t key) {
    // find the slot first
    int slot = key & (this->entries.size() - 1);
    if (this->entries[slot].key == key) {
        return &this->entries[slot];
    } else {
        return nullptr;
    }
}
void Table::store(uint64_t key, int32_t score, Move move, int8_t depth, ScoreFlags flag) {
    // find the slot first
    int slot = key & (this->entries.size() - 1);
    if (this->entries[slot].depth <= depth
        || key != this->entries[slot].key
        || this->generation != this->entries[slot].generation) {
        this->entries[slot].key = key;
        this->entries[slot].bestMove = move;
        this->entries[slot].score = score;
        this->entries[slot].depth = depth;
        this->entries[slot].flag = flag;
        this->entries[slot].generation = this->generation;
    }
}

// Note: anything above absolute value MATE - 1000 is a mate score
int64_t Table::ttToScore(int64_t score, int distance) {
    if (score > (AlphaBeta::MATE - 1000)) { // mate in favor
        return score - distance;
    } else if (score < -(AlphaBeta::MATE - 1000)) { // getting mated
        return score + distance;
    } else {
        return score;
    }
}
int64_t Table::scoreToTT(int64_t score, int distance) {
    if (score > (AlphaBeta::MATE - 1000)) { // mate in favor
        return score + distance;
    } else if (score < -(AlphaBeta::MATE - 1000)) { // getting mated
        return score - distance;
    } else {
        return score;
    }
}
