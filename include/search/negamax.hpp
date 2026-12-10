#pragma once
#include <cstdint>
#include "../core/position.hpp"
#include <optional>

namespace negamax {
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;

    std::optional<Move> bestMove(Position& position, int depth);
    int64_t negamax(Position& position, int depth, int distance);
}