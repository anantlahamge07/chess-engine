#pragma once
#include "types.hpp"
#include "square.hpp"
#include "board.hpp"
#include <sstream> // for std::stringstream
#include <cctype> // for std::isdigit()

class Position {

    private:
        bool initialPosition;
        uint8_t castlingRights;
        Board board;
        Color sideToMove;
        SquareIndex enPassantSquare;
        // this is important for the 50-move rule
        uint8_t halfMoveCount;
        uint32_t fullMoveCount;



    public:
        Position();

        void clearBoard();
        void placePiece(Piece piece, SquareIndex square);
        // all the getters
        const Board& getBoard() const;

        Color getSideToMove() const;

        SquareIndex getEnPassantSquare() const;

        uint8_t getHalfMoveCount() const;
        
        uint32_t getFullMoveCount() const;

        bool getInitialPosition() const;

        uint8_t getCastlingRights() const;

        // all the setters
        void setSideToMove(Color sideToMove);

        void setEnPassantSquare(SquareIndex enPassentSquare);

        void setHalfMoveCount(uint8_t halfMovecount);
        
        void setFullMoveCount(uint32_t fullMovecount);

        bool isSquareOccupied(SquareIndex squareIndex);

        void reset();

        bool fen(const std::string& position);

        bool isValidChar(const char c);

        void makeMove(UndoInfo& undoInfo, Position& position, SquareIndex from, SquareIndex to);
        void undoMove(UndoInfo undoInfo, Position& position, SquareIndex from, SquareIndex to);

        PieceType charToPiece(const char c);


};