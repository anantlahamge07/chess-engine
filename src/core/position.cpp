#include "../../include/core/position.hpp"
#include "../../include/core/board.hpp"



Position::Position(): initialPosition(true), castlingRights(0x0F), board(), sideToMove(Color::WHITE), enPassantSquare(NO_SQUARE), halfMoveCount(0), fullMoveCount(1) {
    this->board.setupInitialBoard();
}

Board Position::getBoard() const {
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
    this->board.setupInitialBoard();
}
