#include <cstdint>
#include "../core/types.hpp"
class NNUE {

    private:
        static constexpr int INPUT_SIZE = 756; // the input layer size
        static constexpr int HL_SIZE = 1024; // the hidden layer size

        static inline int16_t accumulator_weights[INPUT_SIZE][HL_SIZE]{};
        static inline int16_t accumulator_bias[HL_SIZE]{};
        static inline int16_t output_weights[2 * HL_SIZE]{};
        static int16_t output_bias;

        int calculateIndex(SquareIndex sq, PieceType piece, Color sideToMove);

    public:

        NNUE() = default;
        struct Accumulator {
            int16_t values[HL_SIZE];
        };
        int foward(Accumulator* const stm_acc, Accumulator* const nstm_acc);

};
