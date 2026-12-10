#pragma once
#include <vector>
#include <span>
#include "../core/types.hpp"
#include "../core/position.hpp"
// this class generates pseudo legal moves from the current postion

class MoveGenerator {

    
    public:
    
        MoveGenerator() = default;
        static std::vector<Move> generatePseudoLegalMoves(Position &position);
        
        // find the king, then keep only the pseudo-legal moves that don't leave the own king in check
        static std::vector<Move> pseudoSafeMoves(Position& position);
    
    private:

        static void generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static void generateMovesHelper(const Position& position, SquareIndex from, std::span<const Offset> offsets, uint8_t file, uint8_t rank, std::vector<Move>& moves, bool sliding);
        // this assumes that the given fen strings are consistent. It means that if the castling rights are present then the requeired pieces for it has to be present and on the right places
        static void generateCastlingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves);
        static bool isFriendlyPiece(const Position &postion, SquareIndex squareIndex);
        static bool isSquareEmpty(const Position &position, SquareIndex squareIndex);
        static bool castlingIllegal(const Position& position, Move move);
};