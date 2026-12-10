#include "../../include/eval/evaluate.hpp"

namespace evaluation {

    // computes the score of the side to move according to the present pieces on the board
    int eval(const Position& position) {
        int score = 0;
        for (size_t i = 0; i < 64; i++)
        {
            SquareIndex squareIndex;
            squareIndex.square = i;
            Piece piece = position.getBoard().retrievePiece(squareIndex);
            PieceType type = piece.type;
            switch (type)
            {
            case PieceType::BISHOP:
                if (position.getSideToMove() == piece.color) {
                    score += 330;
                } else {
                    score -= 330;
                }
                break;
            case PieceType::PAWN:
                if (position.getSideToMove() == piece.color) {
                    score += 100;
                } else {
                    score -= 100;
                }
                break;
            case PieceType::KNIGHT:
                if (position.getSideToMove() == piece.color) {
                    score += 320;
                } else {
                    score -= 320;
                }
                break;
            case PieceType::QUEEN:
                if (position.getSideToMove() == piece.color) {
                    score += 900;
                } else {
                    score -= 900;
                }
                break;
            case PieceType::ROOK:
                if (position.getSideToMove() == piece.color) {
                    score += 500;
                } else {
                    score -= 500;
                }
                break;
            default:
                break;
            }
            
        }
        return score;
        
    }
}