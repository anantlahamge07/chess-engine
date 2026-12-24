#include "../../include/eval/nnue.hpp"
#include "../../include/eval/activation.hpp"
#include "../../include/core/types.hpp"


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
int NNUE::calculateIndex(const Position& position, SquareIndex sq, PieceType type, Color sideToMove) {
    if (position.getSideToMove() == Color::BLACK) {
        sideToMove = Color::WHITE;
        sq.square ^ 56; // if black to move flip the square vertically
    }
    return (static_cast<int>(sideToMove)) * 64 * 6 + (static_cast<int>(type)) * 64 + sq.square;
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
