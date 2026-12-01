#pragma once
#include "types.hpp"
#include <array>
#include <iostream>


class Board {

    private:
        std::array<Piece, 64> board{};

    public:
        Board() = default;

        bool is_inBound(uint8_t x) const;

        Piece retrievePiece(SquareIndex squareIndex) const;

        void placePiece(Piece piece, SquareIndex squareIndex);

        void movePiece(SquareIndex from, SquareIndex to);

        void removePiece(SquareIndex squareIndex);

        void clearBoard();

        bool is_occupied(SquareIndex squareIndex) const;

        void setupInitialBoard();

        void printBoard() const;

        char pieceToChar(Piece piece) const;
};