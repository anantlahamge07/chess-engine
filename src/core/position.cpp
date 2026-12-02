#include "../../include/core/position.hpp"
#include "../../include/core/board.hpp"



Position::Position() {
    this->reset();
}

const Board& Position::getBoard() const {
    return this->board;
}

SquareIndex Position::getEnPassantSquare() const {
    return this->enPassantSquare;
}


Color Position::getSideToMove() const {
    return this->sideToMove;
}


uint8_t Position::getHalfMoveCount() const {
    return this->halfMoveCount;
}

uint32_t Position::getFullMoveCount() const {
    return this->fullMoveCount;
}

bool Position::getInitialPosition() const {
    return this->initialPosition;
}

// all the setters
void Position::setSideToMove(Color sideToMove) {
    this->sideToMove = sideToMove;
}

void Position::setEnPassantSquare(SquareIndex enPassentSquare) {
    this->enPassantSquare = enPassentSquare;
}

void Position::setHalfMoveCount(uint8_t halfMovecount) {
    this->halfMoveCount = halfMovecount;

}

void Position::setFullMoveCount(uint32_t fullMovecount) {
    this->fullMoveCount = fullMovecount;
}

bool Position::isSquareOccupied(SquareIndex squareIndex) {
    return this->board.is_occupied(squareIndex);
}

void Position::reset() {
    this->initialPosition = true;
    this->castlingRights = 0x0F;
    this->enPassantSquare = NO_SQUARE;
    this->fullMoveCount = 1;
    this->halfMoveCount = 0;
    this->sideToMove = Color::WHITE;
    this->board.setupInitialBoard();
}
void Position::clearBoard() {
    this->board.clearBoard();
}
void Position::placePiece(Piece piece, SquareIndex square) {
    this->board.placePiece(piece, square);
}
