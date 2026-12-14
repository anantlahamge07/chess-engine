#include "../../include/eval/evaluate.hpp"
#include "../../include/utils/piece_square_tables.hpp"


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
    int evalSmarter(const Position& position) {

        // Note: taken from PeSTO's Evaluation Function
        int mg_value[6] = { 82, 337, 365, 477, 1025,  0};
        int eg_value[6] = { 94, 281, 297, 512,  936,  0};

        // each piece has these values one for middle game and one for endgame
        int mg[2] = {0};
        int eg[2] = {0};

        int gamephaseInc[12] = {0,0,1,1,1,1,2,2,4,4,0,0}; // p n b r q k

        const int* mg_table = nullptr;
        const int* eg_table = nullptr;

        int gamePhase = 0;

        for (size_t i = 0; i < 64; i++)
        {
            int j;
            SquareIndex sq;
            sq.square = i;
            Piece piece = position.getBoard().retrievePiece(sq);
            if (piece.type == PieceType::NONE) { // skip the blank squares
                continue;
            }
            switch (piece.type)
            {
            case PieceType::BISHOP:
                mg_table = mg_bishop_table;
                eg_table = eg_bishop_table;
                break;
            case PieceType::PAWN:
                mg_table = mg_pawn_table;
                eg_table = eg_pawn_table;
                break;
            case PieceType::KNIGHT:
                mg_table = mg_knight_table;
                eg_table = eg_knight_table;
                break;
            case PieceType::QUEEN:
                mg_table = mg_queen_table;
                eg_table = eg_queen_table;
                break;
            case PieceType::ROOK:
                mg_table = mg_rook_table;
                eg_table = eg_rook_table;
                break;
            case PieceType::KING:
                mg_table = mg_king_table;
                eg_table = eg_king_table;
                break;
            default:
                break;
            }

            if (piece.color == Color::WHITE) {
                j = i ^ 56; // flips the rank, and keeps the file
            } else {
                j = i;
            }
            mg[static_cast<int>(piece.color)] += mg_value[static_cast<int>(piece.type) - 1] + mg_table[j];
            eg[static_cast<int>(piece.color)] += eg_value[static_cast<int>(piece.type) - 1] + eg_table[j];
            gamePhase += gamephaseInc[(static_cast<int>(piece.type) - 1)];
        }
        
        // tapered evaluation
        //Note: taken from PeSTO's Evaluation Function
        int mgScore = mg[static_cast<int>(Color::WHITE)] - mg[static_cast<int>(Color::BLACK)];
        int egScore = eg[static_cast<int>(Color::WHITE)] - eg[static_cast<int>(Color::BLACK)];
        int mgPhase = gamePhase;
        if (mgPhase > 24) mgPhase = 24; // cap at 24
        int egPhase = 24 - mgPhase;
        
        if (position.getSideToMove() == Color::WHITE) {
            return (mgScore * mgPhase + egScore * egPhase) / 24;
        } else {
            return -((mgScore * mgPhase + egScore * egPhase) / 24);
        }

    }
}