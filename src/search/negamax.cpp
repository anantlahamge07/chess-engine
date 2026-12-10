#include "../../include/search/negamax.hpp"
#include "../../include/movegen/move_generator.hpp"
#include "../../include/eval/evaluate.hpp"

namespace negamax {
    int64_t negamax(Position& position, int depth) {

        if (depth == 0) {
            return evaluation::eval(position);
        }
        int64_t bestScore = INT16_MIN;
        int64_t score = 0;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // get the safe moves form the current position
        for (Move move: safeMoves) {
            std::optional<UndoInfo> undoInfo = position.makeMove(move); // play the move
            if (!undoInfo.has_value()) continue;

            // Note: main idea of negamax:
            // my score = -(my opponent's best score after my move)
            score = -(negamax(position, depth - 1));

            if (score > bestScore) { 
                bestScore = score; // update the best score
            }
            position.undoMove(move, undoInfo.value());
        }
        return bestScore;
    }
    
}