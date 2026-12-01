#include "../../include/movegen/move_generator.hpp"
#include "../../include/core/square.hpp"
#include "../../include/core/types.hpp"

constexpr const Offset knightOffsets[8] = {
    {1, 2},
    {2, 1},
    {2, -1},
    {1, -2},
    {-1, -2},
    {-2, -1},
    {-2, 1},
    {-1, 2}
};

constexpr const Offset kingOffsets[8] = {
    { 0, +1}, {+1, +1}, {+1,  0}, {+1, -1},
    { 0, -1}, {-1, -1}, {-1,  0}, {-1, +1}
};

// Sliders: each offset is a DIRECTION, repeated until blocked
constexpr const Offset rookDirections[4] = {
    { 0, +1},   // up
    { 0, -1},   // down
    {+1,  0},   // right
    {-1,  0}    // left
};

constexpr const Offset bishopDirections[4] = {
    {+1, +1},   // up-right
    {-1, +1},   // up-left
    {+1, -1},   // down-right
    {-1, -1}    // down-left
};

constexpr const Offset queenDirections[8] = {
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
void MoveGenerator::generateMovesHelper(const Position& position, SquareIndex from, std::span<const Offset> offsets, uint8_t file, uint8_t rank, std::vector<Move>& moves, bool sliding) {

    for (const Offset& offset: offsets) {
        while (true) {
            uint8_t newFile = file + offset.file;
            uint8_t newRank = rank + offset.rank;

            bool inBound = newFile <= 7 && newRank <= 8;
            if (!inBound) {
                break;
            }
            SquareIndex to{(8 * (newRank - 1)) + newFile};
            if (isFriendlyPiece(position, to) && !isSquareEmpty(position, to)) {
                break;
            }
            Move move{
                .from = from,
                .to = to,
                .promotion = PieceType::NONE,
                .moveFlags = MoveFlags::NONE
            };
            moves.push_back(move);
            // if the enemy's piece is on the destination, we would add it and then break
            if (position.getBoard().retrievePiece(to).color != position.getSideToMove()) {
                break;
            }
            if (!sliding) {
                return;
            }
        }
    
    }
}
// first the jumpers(Knight and King)
void MoveGenerator::generateKnightMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, knightOffsets, file, rank, moves, false);
}
void MoveGenerator::generateKingMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, kingOffsets, file, rank, moves, false);
}
// TODO: implement me
void MoveGenerator::generatePawnMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    return;
}
void MoveGenerator::generateBishopMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, bishopDirections, file, rank, moves, true);
}
void MoveGenerator::generateRookMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, rookDirections, file, rank, moves, true);
}
void MoveGenerator::generateQueenMoves(const Position& position, SquareIndex from, std::vector<Move>& moves) {
    uint8_t file = from.square % 8;
    uint8_t rank = getRank(from);
    MoveGenerator::generateMovesHelper(position, from, queenDirections, file, rank, moves, true);
}
        
