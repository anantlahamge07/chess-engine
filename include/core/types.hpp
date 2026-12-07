#pragma once
#include <cstdint>

// constants for board dimensions
#define ROWS 8
#define COLUMNS 8

enum class Color: uint8_t {
    WHITE,
    BLACK
};

enum class PieceType: uint8_t {
    NONE,
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING
};

enum class CastlingRights: uint8_t {
    WHITE_KINGSIDE = 0x01,
    WHITE_QUEENSIDE = 0x02,
    BLACK_KINGSIDE = 0x04,
    BLACK_QUEENSIDE = 0x08
};

// struct representing a pice of the game
struct Piece {
    PieceType type;
    Color color;
};
// represents an empty piece
constexpr Piece EmptyPiece{
    PieceType::NONE,
    Color::WHITE
};


// represents a square integer between 0 and 63 (for each square of the chess board)
struct SquareIndex {
    uint8_t square;
};
constexpr SquareIndex NO_SQUARE{64};

struct Offset {
    int file;
    int rank;
};
// flags for special moves
enum class MoveFlags {
    NONE,   // added to represent a normal move
    EN_PASSANT,
    PROMOTION,
    CASTLE,
    DOUBLE_PAWN_PUSH
};

struct Move {
    SquareIndex from;
    SquareIndex to;
    PieceType promotion;
    MoveFlags moveFlags;
};

// for undoMove
struct UndoInfo {
    Piece piece;
    uint8_t castlingRights;
    SquareIndex enPassantSquare;
    uint8_t halfMoveCount;
    
};
// TODO:: implement me
// // represents 64 squares using a 64 bit integer
// uint64_t bitBoard;
