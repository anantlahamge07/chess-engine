#pragma once
#include <cstdint>
#include "../core/position.hpp"

namespace negamax {
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;
    int64_t negamax(Position& position, int depth, int distance);
}