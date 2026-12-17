#include "../../include/search/tt.hpp"
#include <bit> // for std::bit_floor

void Table::resize(int megabytes) {
    uint8_t noOfEntries = (megabytes * 1024 * 1024) / sizeof(Entry);
    int size = std::bit_floor(noOfEntries);
    this->entries.resize(size, Entry{});
}

void Table::clear() {
    std::fill(this->entries.begin(), this->entries.end(), Entry{});
}
void Table::newSearch() {
    for (size_t i = 0; i < this->entries.size(); i++)
    {
        this->entries[i].generation++;
    }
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
void Table::store(uint64_t key, uint64_t score, Move move, int8_t depth, uint8_t flag) {
    // find the slot first
    int slot = key & (this->entries.size() - 1);
    if (this->entries[slot].depth <= depth) {
        this->entries[slot].key = key;
        this->entries[slot].bestMove = move;
        this->entries[slot].score = score;
        this->entries[slot].depth = depth;
        this->entries[slot].flag = flag;
    }

}