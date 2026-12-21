#pragma once
#include <cstdint>
#include "../core/position.hpp"
#include <optional>


namespace AlphaBeta
{
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;
    constexpr int R = 2; // for Null move pruning
    constexpr int SCORE_OFFSET = 1000000; // so that captures stays ahead of the quiet moves
    constexpr int KILLER1 = 900000; // so that captures stays ahead of the quiet moves
    constexpr int KILLER2 = 800000; // so that captures stays ahead of the quiet moves
    constexpr int pieceValues[6] = {1, 3, 3, 5, 9, 10}; // p n b r q k
    inline int logValues[64][64] = {};
    std::optional<Move> bestMove(Position& position, int depth, SearchInfo& searchInfo, const std::optional<Move>& lastBest = std::nullopt);
    std::vector<Capture> captureOrdering(Position& position, const std::vector<Move>& safeMoves, int distance, SearchInfo* searchInfo = nullptr);
    void computeLogValues();
    bool isSameMove(const Move& move1, const Move& move2);
    int64_t alphaBeta(Position& position, int depth, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta, bool nullAllowed = true);
    int64_t quiescence(Position& position, int distance, SearchInfo& searchInfo, int64_t alpha, int64_t beta);
}
