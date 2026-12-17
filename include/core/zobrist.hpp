#pragma once
#include <cstdint>

namespace Zobrist {

    // all the transposition tables
    inline uint64_t pieceTT[2][6][64] = {};
    inline uint64_t colorTT[2] = {};
    inline uint64_t castleTT[16] = {};
    inline uint64_t enPassantTT[8] = {};

    void init();
}
