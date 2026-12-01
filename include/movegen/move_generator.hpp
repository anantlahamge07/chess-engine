#pragma once
#include <vector>
#include "../core/types.hpp"
#include "../core/position.hpp"
// this class generates pseudo legal moves from the current postion

class MoveGenerator {

    
    public:
    
        MoveGenerator() = default;
        void generatePseudoLegalMoves(const Position &position);
    
    private:

        void generatePawnMoves();
        void generateKnightMoves(Position& position, SquareIndex from, std::vector<Move>& moves);
        void generateBishopMoves(Position& position, SquareIndex from, std::vector<Move>& moves);
        void generateRookMoves(Position& position, SquareIndex from, std::vector<Move>& moves);
        void generateQueenMoves(Position& position, SquareIndex from, std::vector<Move>& moves);
        void generateKingMoves(Position& position, SquareIndex from, std::vector<Move>& moves);
        
        bool isFriendlyPiece(const Position &postion, SquareIndex squareIndex);
        bool isSquareEmpty(const Position &position, SquareIndex suqareIndex);
};