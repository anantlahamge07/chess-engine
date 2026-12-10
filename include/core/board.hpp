#pragma once
#include "types.hpp"
#include <array>
#include <vector> // for std::vector<>
#include <optional> // for std::optional
#include <iostream>



class Board {

    private:
        std::array<Piece, 64> board{};

        // helpers
        bool is_inBound(uint8_t x) const;
        char pieceToChar(Piece piece) const;
        
    public:

        Board() = default;
        
        bool is_occupied(SquareIndex squareIndex) const;
        std::vector<std::optional<SquareIndex>> getKingSquares() const;

        Piece retrievePiece(SquareIndex squareIndex) const;

        void placePiece(Piece piece, SquareIndex squareIndex);

        void movePiece(SquareIndex from, SquareIndex to);

        void removePiece(SquareIndex squareIndex);

        void clearBoard();


        void setupInitialBoard();

        void printBoard() const;

};