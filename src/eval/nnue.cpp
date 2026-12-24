#include "../../include/eval/nnue.hpp"
#include "../../include/eval/activation.hpp"
#include "../../include/core/types.hpp"


int32_t NNUE::foward(const Accumulator& stm_acc, const Accumulator& nstm_acc) {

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

