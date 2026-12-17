#pragma once

namespace Zobrist {

    // all the transposition tables
    int pieceTT[2][6][64] = {};
    int colorTT[2] = {};
    int castleTT[16] = {};
    int enPassantTT[8] = {};

    void init();
}
