#include "../../include/perft/perft.hpp"

namespace perft {

    uint64_t perft(Position& position, int depth) {
        if (depth == 0) { // base case (leaf)
            return 1;
        }
        uint64_t counter = 0;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position); // generate the safe moves from our move generator
        for (Move move: safeMoves) {
            std::optional<UndoInfo> undoInfo = position.makeMove(move); // make the move
            if (!undoInfo.has_value()) continue; // technically shouldn't happen, but still do thw check for the safer side
            counter += perft(position, depth - 1); // recurse along the depth
            position.undoMove(move, undoInfo.value()); // undo the move
        }
        return counter;
    }
}
