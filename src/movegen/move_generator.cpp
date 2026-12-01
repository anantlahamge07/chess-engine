#include "../../include/movegen/move_generator.hpp"
#include "../../include/core/square.hpp"
#include "../../include/core/types.hpp"

constexpr const int knightOffsets[8][2] = {
    {1, 2},
    {2, 1},
    {2, -1},
    {1, -2},
    {-1, -2},
    {-2, -1},
    {-2, 1},
    {-1, 2}
};

constexpr int kingOffsets[8][2] = {
    { 0, +1}, {+1, +1}, {+1,  0}, {+1, -1},
    { 0, -1}, {-1, -1}, {-1,  0}, {-1, +1}
};

// Sliders: each offset is a DIRECTION, repeated until blocked
constexpr int rookDirections[4][2] = {
    { 0, +1},   // up
    { 0, -1},   // down
    {+1,  0},   // right
    {-1,  0}    // left
};

constexpr int bishopDirections[4][2] = {
    {+1, +1},   // up-right
    {-1, +1},   // up-left
    {+1, -1},   // down-right
    {-1, -1}    // down-left
};

constexpr int queenDirections[8][2] = {
    { 0, +1}, { 0, -1}, {+1,  0}, {-1,  0},   // rook
    {+1, +1}, {-1, +1}, {+1, -1}, {-1, -1}    // bishop
};
std::vector<Move> MoveGenerator::generatePseudoLegalMoves(const Position &position) {
    const Board& board = position.getBoard();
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
// first the jumpers(Knight and King)
void MoveGenerator::generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    for (const auto& offset: knightOffsets) {
        uint8_t newFile = file + offset[0];
        uint8_t newRank = rank + offset[1];
        bool inBound = newFile <= 7 && newRank <= 8;
        if (!inBound) {
            continue;
        }
        SquareIndex to{(8 * (newRank - 1)) + newFile};
        if (isFriendlyPiece(position, to) && !isSquareEmpty(postion, to)) {
            continue;
        }
        Move move{
            .from = from,
            .to = to,
            .moveFlags = MoveFlags::NONE,
            .promotion = PieceType::NONE
        };
        moves.push_back(move);

    }
    
}
void  MoveGenerator::generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void  MoveGenerator::generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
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
        
