#pragma once
#include <cstdint>
#include "../core/position.hpp"

namespace negamax {
    constexpr int INF = 1000000;
    int64_t negamax(Position& position, int depth);
}