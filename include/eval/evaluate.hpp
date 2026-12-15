#pragma once
#include "../core/position.hpp"

namespace evaluation{
    constexpr int WHITE = 0;
    constexpr int BLACK = 1;
    int eval(const Position& position);
    int evalSmarter(const Position& position);
}