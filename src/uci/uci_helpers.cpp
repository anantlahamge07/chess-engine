#include "../../include/uci/uci_helpers.hpp"
#include "../../include/core/square.hpp"
#include "../../include/movegen/move_generator.hpp"
#include <iostream>


namespace uciHelpers {

    std::string moveToString(const Move& move) {
        std::string result;
        SquareIndex from = move.from;
        SquareIndex to = move.to;

        bool isPromotion = (move.moveFlags == MoveFlags::PROMOTION);

        char file = files[(from.square % 8)]; // getting the file
        uint8_t rank = (from.square / 8) + 1; // getting the rank
        char fileTo = files[(to.square % 8)]; // getting the file
        uint8_t rankTo = (to.square / 8) + 1; // getting the rank

        result += file;
        result += static_cast<char>('0' + rank);
        // std::cout << result << "\n";
        result += fileTo;
        result += static_cast<char>('0' + rankTo);
        // std::cout << result << "\n";

        if (isPromotion) {
            PieceType type = move.promotion;
            switch (type)
            {
            case PieceType::BISHOP:
                result += 'b';
                break;
            case PieceType::KNIGHT:
                result += 'n';
                break;
            case PieceType::QUEEN:
                result += 'q';
                break;
            case PieceType::ROOK:
                result += 'r';
                break;
            case PieceType::PAWN:
                result += 'p';
                break;
            default:
                break;
            }
        }
        return result;

    }
    
    std::optional<Move> stringToMove(Position& position, const std::string moveAsString) {
        std::optional<Move> result;
        if (moveAsString.empty()) return std::nullopt;
        std::vector<Move> safeMoves = MoveGenerator::pseudoSafeMoves(position);
        for (Move move: safeMoves)
        {
            std::string moveToStr = moveToString(move);
            if (moveToStr == moveAsString) {
                result = move;
                return result;
            }
        }
        
        return std::nullopt;
    }
}