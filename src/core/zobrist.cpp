#include "../../include/core/zobrist.hpp"
#include <random>

namespace Zobrist {

    void init() {
        std::mt19937 mt;

        mt.seed(45218965);

        for (size_t i = 0; i < 2; i++)
        {
            for (size_t j = 0; j < 6; j++)
            {
                for (size_t k = 0; k < 64; k++)
                {
                    pieceTT[i][j][k] = mt();
                }
                
            }
            
        }
        for (size_t i = 0; i < 2; i++)
        {
            colorTT[i] = mt();
        }

        for (size_t i = 0; i < 16; i++)
        {
            castleTT[i] = mt();
        }
        for (size_t i = 0; i < 8; i++)
        {
            enPassantTT[i] = mt();
        }
        
    }
}