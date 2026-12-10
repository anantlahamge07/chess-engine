#include "../../include/search/negamax.hpp"
#include "../../include/movegen/move_generator.hpp"
#include "../../include/eval/evaluate.hpp"

namespace negamax {
    int64_t negamax(Position& position, int depth, int distance) {

        if (depth == 0) {
            return evaluation::eval(position);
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
            score = -(negamax(position, depth - 1, distance + 1));

            if (score > bestScore) { 
                bestScore = score; // update the best score
            }
            position.undoMove(move, undoInfo.value());
        }
        return bestScore;
    }
    
}