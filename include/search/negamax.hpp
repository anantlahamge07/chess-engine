#pragma once
#include <cstdint>
#include "../core/position.hpp"
#include <optional>

namespace negamax {
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;

    int64_t elapsedTime(const SearchInfo& searchInfo);
    std::optional<Move> bestMove(Position& position, int depth, SearchInfo& searchInfo);
    int64_t negamax(Position& position, int depth, int distance, SearchInfo& searchInfo);
}