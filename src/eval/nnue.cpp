#include "../../include/eval/nnue.hpp"
#include "../../include/eval/activation.hpp"
#include "../../include/core/types.hpp"
#include <fstream>

namespace fs = std::filesystem;

void NNUE::init(Accumulator& acc, const Position& position, Color perspective) {
    for (size_t i = 0; i < HL_SIZE; i++)
    {
        acc.values[i] = accumulator_bias[i];
    }
    for (uint8_t i = 0; i < 64; i++)
    {
        SquareIndex s = {.square = i};
        Piece piece = position.getBoard().retrievePiece(s);
        if (piece.type == PieceType::NONE) {
            continue;
        }
        int index = calculateIndex(s, piece.type, static_cast<int>(piece.color), perspective);
        accumulatorAdd(acc, index);
    }
    
}

// TODO: add SIMD (AVX)
int32_t NNUE::forward(const Accumulator& stm_acc, const Accumulator& nstm_acc) {

    int32_t result = 0;

    // dot product with the weights
    for (size_t i = 0; i < HL_SIZE; i++)
    {
        result += (Activation::CReLU(stm_acc.values[i], 0, QA)) * output_weights[i];
        result += (Activation::CReLU(nstm_acc.values[i], 0, QA)) * output_weights[i + HL_SIZE];
    }

    result += output_bias;
    result *= SCALE;
    result /= (QA * QB);
    return result;
}
int NNUE::calculateIndex(SquareIndex sq, PieceType type, int pieceColor, Color perspective) const {
    if (perspective == Color::BLACK) {
        pieceColor =  (1 - pieceColor);
        sq.square ^= 56; // if black to move flip the square vertically
    }
    return (pieceColor) * 64 * 6 + (static_cast<int>(type) - 1) * 64 + sq.square;
}


// Note: because of the activation function these efficient updates can only be performed on the first hidden layer
void NNUE::accumulatorAdd(Accumulator& accumulator, size_t index) {
    for (size_t i = 0; i < HL_SIZE; i++)
    {
        accumulator.values[i] += this->accumulator_weights[index][i];
    }
}
void NNUE::accumulatorSub(Accumulator& accumulator, size_t index) {
    for (size_t i = 0; i < HL_SIZE; i++)
    {
        accumulator.values[i] -= this->accumulator_weights[index][i];
    }
}

void NNUE::helperForUpdate(AccumulatorPair& acc, bool turnOn, const Piece& piece, SquareIndex& sq) {
    int indexAsWhite = calculateIndex(sq, piece.type, static_cast<int>(piece.color), Color::WHITE);
    int indexAsBlack = calculateIndex(sq, piece.type, static_cast<int>(piece.color), Color::BLACK);
    if (turnOn) {
        // incremental updates for the piece on from (turning on)
        accumulatorAdd(acc.white, indexAsWhite);
        accumulatorAdd(acc.black, indexAsBlack);
    } else {
        // incremental updates for the piece on from (turning off)
        accumulatorSub(acc.white, indexAsWhite);
        accumulatorSub(acc.black, indexAsBlack);
    }
}
void NNUE::update(const AccumulatorPair& previouAcc, AccumulatorPair& currentAcc, const Move& move, const Piece& movingPiece, const  Piece& capturedPiece) {
    // copy the old values
    currentAcc.black = previouAcc.black;
    currentAcc.white = previouAcc.white;
    SquareIndex from = move.from;
    SquareIndex to = move.to;
    NNUE::helperForUpdate(currentAcc, false, movingPiece, from);
    uint8_t square = to.square;
    SquareIndex rookIndexFrom;
    SquareIndex rookIndexTo;
    Piece rook;
    Piece promotion;
    SquareIndex besidePawn;
    if (move.moveFlags == MoveFlags::EN_PASSANT) { // if en passant
        if (movingPiece.color == Color::WHITE) {
            besidePawn.square = move.to.square - 8;
        } else {
            besidePawn.square = move.to.square + 8;
        }
    }
    if (capturedPiece.type != PieceType::NONE) { // if it is a capture
        if (move.moveFlags == MoveFlags::EN_PASSANT) {
            NNUE::helperForUpdate(currentAcc, false, capturedPiece, besidePawn);
        } else {
            NNUE::helperForUpdate(currentAcc, false, capturedPiece, to);
        }
    }
    switch (move.moveFlags)
    {
    case MoveFlags::CASTLE:
        switch (square)
        {
            case 6: // right white rook
                rookIndexFrom.square = square + 1; // rook from
                rookIndexTo.square = square - 1; // rook destination
                break;
            case 2: // left white rook
                rookIndexFrom.square = square - 2; // rook from
                rookIndexTo.square = square + 1; // rook destination
                break;
            case 62: // right black rook
                rookIndexFrom.square = square + 1; // rook from
                rookIndexTo.square = square - 1; // rook destination
                break;
            case 58: // left black rook
                rookIndexFrom.square = square - 2; // rook from
                rookIndexTo.square = square + 1; // rook destination
                break;
            default:
                break;
        }
        rook.color = movingPiece.color;
        rook.type = PieceType::ROOK;
        NNUE::helperForUpdate(currentAcc, false, rook, rookIndexFrom);
        NNUE::helperForUpdate(currentAcc, true, rook, rookIndexTo);
        break;
    case MoveFlags::PROMOTION:
        promotion.color = movingPiece.color;
        promotion.type = move.promotion;
        NNUE::helperForUpdate(currentAcc, true, promotion, to); // add the promoted piece
        break;
    case MoveFlags::EN_PASSANT:
        
        break;
    default:
        break;
    }
    if (move.moveFlags != MoveFlags::PROMOTION) { // add the piece on to except for the promotion
        NNUE::helperForUpdate(currentAcc, true, movingPiece, to);
    }
}
bool NNUE::weightLoader(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) { // cannot open the file
        return false;
    }

    file.read(reinterpret_cast<char*>(accumulator_weights), sizeof(accumulator_weights));
    file.read(reinterpret_cast<char*>(accumulator_bias), sizeof(accumulator_bias));
    file.read(reinterpret_cast<char*>(output_weights), sizeof(output_weights));
    file.read(reinterpret_cast<char*>(&output_bias), sizeof(output_bias));

    if (!file) return false; // the file is too short
    auto totalSize = fs::file_size(path); // the total size of the file
    auto pos = static_cast<std::uintmax_t> (file.tellg());
    return (totalSize - pos) < 64; // return if the file is used up or not
}