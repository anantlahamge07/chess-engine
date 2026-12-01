#pragma once
#include <vector>
#include "../core/types.hpp"
#include "../core/position.hpp"
// this class generates pseudo legal moves from the current postion

class MoveGenerator {

    
    public:
    
        MoveGenerator() = default;
        static std::vector<Move> generatePseudoLegalMoves(const Position &position);
    
    private:

        static void generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        
        bool static isFriendlyPiece(const Position &postion, SquareIndex squareIndex);
        bool static isSquareEmpty(const Position &position, SquareIndex suqareIndex);
};