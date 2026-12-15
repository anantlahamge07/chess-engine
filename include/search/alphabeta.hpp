#pragma once
#include <cstdint>
#include "../core/position.hpp"
#include <optional>
 

namespace AlphaBeta
{
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;

    std::optional<Move> bestMove(Position& position, int depth, SearchInfo& searchInfo);
    std::vector<Capture> captureOrdering(Position& position, std::vector<Move> safeMoves);
    int64_t alphaBeta(Position& position, int depth, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta);
    int64_t quiescence(Position& position, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta);
}
