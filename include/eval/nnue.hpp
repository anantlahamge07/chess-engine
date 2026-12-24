#include <cstdint>
#include "../core/types.hpp"
class NNUE {

    private:
        static constexpr int INPUT_SIZE = 756; // the input layer size
        static constexpr int QA = 255;
        static constexpr int QB = 64;
        static constexpr int SCALE = 400;

        static inline int16_t accumulator_weights[INPUT_SIZE][HL_SIZE]{};
        static inline int16_t accumulator_bias[HL_SIZE]{};
        static inline int16_t output_weights[2 * HL_SIZE]{};
        static int16_t output_bias;
    public:

        NNUE() = default;
        int32_t foward(const Accumulator& stm_acc, const Accumulator& nstm_acc);

};
