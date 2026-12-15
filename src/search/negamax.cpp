#include "../../include/search/negamax.hpp"
#include "../../include/search/alphabeta.hpp"
#include "../../include/movegen/move_generator.hpp"
#include "../../include/core/types.hpp"
#include "../../include/eval/evaluate.hpp"

namespace negamax {

    // Note: return value is in ms
    int64_t elapsedTime(const SearchInfo& searchInfo) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - searchInfo.startTime).count();
    }
    // function returning the best move to take according to the best score
    std::optional<Move> bestMove(Position& position, int depth, SearchInfo& searchInfo) {

        std::optional<Move> result;
        if (depth <= 0) return result; // no best move at depth <= 0
        Move bestMove;
        int64_t bestScore = -INF;
        int64_t score = 0;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // generate the safe moves from our move generator
        if (safeMoves.empty()) return result; // no safe moves present
        for (Move move: safeMoves) {
            std::optional<UndoInfo> undoInfo = position.makeMove(move); // make the move
            if (!undoInfo.has_value()) continue;

            // Note: here we take the negative again, because after makeMove the side has already been flipped
            // so negamax returns the score for the opponent
            score = -(negamax(position, depth - 1, 1, searchInfo));

            if (score > bestScore) { // update the best score and the best move
                bestMove = move; 
                bestScore = score;
            }
            position.undoMove(move, undoInfo.value()); // undo the move
            if (searchInfo.stopped) { // this depth didn't finished
                return std::nullopt;
            }
        }
        result = bestMove;
        return result;
    }
    

    // Note: negamax returns the score for the side to move from the given position
    // distance param showing how deep we went, so that mates in small number of moves can be distinguished from the mates with larger number of moves
    int64_t negamax(Position& position, int depth, int distance, SearchInfo& searchInfo) {

        searchInfo.counter++; // increment the counter
        if (searchInfo.counter % 2048 == 0) {
            if (elapsedTime(searchInfo) >= searchInfo.timeBudget) {
                searchInfo.stopped = true;
            }
        }
        if (searchInfo.stopped) {
            return 0;
        }
        if (depth == 0) {
            return evaluation::evalSmarter(position);
        }
        int64_t bestScore = -INF;
        int64_t score = 0;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // get the safe moves form the current position

        // Note: two cases, where there are no legal moves
        // 1. when the king is in check, and has no place to move
        // 2. stalemate
        if (safeMoves.empty()) {
            std::vector<std::optional<SquareIndex>> kingSquares = position.getBoard().getKingSquares(); // get the squares of the king
            Color sideToMove = position.getSideToMove();
            Color enemyColor = position.getSideToMove() == Color::WHITE ? Color::BLACK : Color::WHITE;
            for (std::optional<SquareIndex> square: kingSquares) {
                if (!square.has_value()) continue;
                Piece piece = position.getBoard().retrievePiece(square.value());
                if (piece.color == sideToMove) { // the side to move's king
                    if (position.isSquareAttacked(square.value(), enemyColor)) { // side to move has lost
                        return -(MATE - distance);
                    }
                }
            }
            return 0;
        }
        for (Move move: safeMoves) {
            std::optional<UndoInfo> undoInfo = position.makeMove(move); // play the move
            if (!undoInfo.has_value()) continue;

            // Note: main idea of negamax:
            // my score = -(my opponent's best score after my move)
            score = -(negamax(position, depth - 1, distance + 1, searchInfo));

            if (score > bestScore) {
                bestScore = score; // update the best score
            }
            position.undoMove(move, undoInfo.value());
            if (searchInfo.stopped) {
                return 0;
            }
        }
        return bestScore;
    }
    
}