#pragma once
#include <vector>
#include "../core/types.hpp"
#include "../core/position.hpp"
// this class generates pseudo legal moves from the current postion

class MoveGenerator {

    
    public:
    
        MoveGenerator() = default;
        std::vector<Move> static generatePseudoLegalMoves(const Position &position);
    
    private:

        void static generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        void static generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        void static generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        void static generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        void static generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        void static generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        
        bool static isFriendlyPiece(const Position &postion, SquareIndex squareIndex);
        bool static isSquareEmpty(const Position &position, SquareIndex suqareIndex);
};