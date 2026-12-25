#pragma once
#include <cstdint>
#include <chrono>
#include <vector>

// constants for board dimensions
#define ROWS 8
#define COLUMNS 8

// for NNUE
static constexpr int HL_SIZE = 1024; // the hidden layer size
struct Accumulator {
    int16_t values[HL_SIZE];
};
struct AccumulatorPair {
    Accumulator white;
    Accumulator black;
};

// the safety margin for time budget
constexpr int64_t MOVE_OVERHEAD = 50; // in ms
enum class Color: uint8_t {
    WHITE,
    BLACK
};

enum class PieceType: uint8_t {
    NONE, // for empty pieces(empty squares)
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

struct Capture {
    Move move;
    int score; // for MVV-LVA
    bool isCapture; // to distinguish between quiet and captures
};

// for undoMove
struct UndoInfo {
    Piece piece;
    uint8_t castlingRights;
    SquareIndex enPassantSquare;
    uint8_t halfMoveCount;
    uint64_t hash;
};

// for negamax
struct SearchInfo {
    std::chrono::steady_clock::time_point startTime;
    int64_t timeBudget = 0; // in ms for this move
    bool stopped = false;
    int64_t counter = 0; // the node counter
    Move killerMoves[64][2]{}; // for the killer moves (indexed by distance from the root not by depth)
    int32_t history[2][64][64]{}; // for History heuristic indexed by side to move and from and to squares
    std::vector<AccumulatorPair> stack = std::vector<AccumulatorPair>(128, AccumulatorPair{});// for NNUE
};
// TODO:: implement me
// // represents 64 squares using a 64 bit integer
// uint64_t bitBoard;

// TODO:: move somewhere else 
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

constexpr const Offset pawnOffsetsWhite[2] = {
    {-1, +1}, {+1, +1}
};
constexpr const Offset pawnOffsetsBlack[2] = {
    {-1, -1}, {+1, -1}
};