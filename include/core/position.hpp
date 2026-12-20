#pragma once
#include "types.hpp"
#include "square.hpp"
#include "board.hpp"
#include <sstream> // for std::stringstream
#include <cctype> // for std::isdigit()
#include <span> // for std::span
class Position {

    private:

        std::vector<uint64_t> hashHistory;
        bool initialPosition;
        uint8_t castlingRights;
        Board board;
        Color sideToMove;
        SquareIndex enPassantSquare;
        // this is important for the 50-move rule
        uint8_t halfMoveCount;
        uint32_t fullMoveCount;
        uint64_t hash;
        
        // helpers
        void removeRights(SquareIndex squareIndex);
        
        bool isValidChar(const char c);
        
        PieceType charToPiece(const char c);

        bool checkThreat(SquareIndex square, PieceType pieceType, Color color) const;

        uint64_t computeHash();
        bool checkThreatHelper(SquareIndex square, std::span<const Offset> offsets, PieceType type, Color color, bool sliding) const;

    public:
        Position();

        void clearBoard();
        void placePiece(Piece piece, SquareIndex square);
        // all the getters

        const std::vector<uint64_t>& getHashHistory() const;
        uint64_t getHash() const;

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

        std::optional<UndoInfo> makeMove(Move move);

        // for null move pruning
        std::optional<UndoInfo> makeNullMove(void);
        void undoNullMove(UndoInfo undoInfo);

        void undoMove(Move move, UndoInfo undoInfo);
        
        bool isInCheck(void);


        bool isSquareAttacked(SquareIndex square, Color color) const;


};