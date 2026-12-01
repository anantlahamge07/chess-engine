#include "../../include/movegen/move_generator.hpp"

std::vector<Move> MoveGenerator::generatePseudoLegalMoves(const Position &position) {
    Board board = position.getBoard();
    std::vector<Move> moves;
    for (uint8_t i = 0; i < 64; i++)
    {
        SquareIndex squareIndex ;
        squareIndex.square = i;
        // getting the piece on the ith index
        Piece piece = board.retrievePiece(squareIndex);
        // we just want to generate moves for our pieces, not for the opponent's pieces
        // we will also skip if the square is empty
        if (!isFriendlyPiece(position, squareIndex) || isSquareEmpty(position, squareIndex)) {
            continue;
        }
        switch (piece.type)
        {
        case PieceType::BISHOP:
            generateBishopMoves(position, squareIndex, moves);
            break;
        case PieceType::PAWN:
            generatePawnMoves(position, squareIndex, moves);
            break;
        case PieceType::KNIGHT:
            generateKnightMoves(position, squareIndex, moves);
            break;
        case PieceType::QUEEN:
            generateQueenMoves(position, squareIndex, moves);
            break;
        case PieceType::KING:
            generateKingMoves(position, squareIndex, moves);
            break;
        case PieceType::ROOK:
            generateRookMoves(position, squareIndex, moves);
            break;
        default:
            break;
        }
    }
    return moves;
}

bool MoveGenerator::isFriendlyPiece(const Position &position, SquareIndex squareIndex) {
    return position.getBoard().retrievePiece(squareIndex).color == position.getSideToMove();
}
bool MoveGenerator::isSquareEmpty(const Position &position, SquareIndex squareIndex) {
    return !(position.getBoard().is_occupied(squareIndex));
}
void  MoveGenerator::generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
        
