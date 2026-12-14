#pragma once
#include "../core/position.hpp"

namespace evaluation{
    constexpr int BLACK = 0;
    constexpr int WHITE = 1;
    int eval(const Position& position);
}