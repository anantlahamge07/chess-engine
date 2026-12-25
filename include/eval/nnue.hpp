#pragma once
#include <cstdint>
#include "../core/types.hpp"
#include "../core/position.hpp"
#include <filesystem> // for std::path
namespace fs = std::filesystem;

class NNUE {

    private:
        static constexpr int INPUT_SIZE = 768; // the input layer size
        static constexpr int QA = 255;
        static constexpr int QB = 64;
        static constexpr int SCALE = 400;

        static inline int16_t accumulator_weights[INPUT_SIZE][HL_SIZE]{};
        static inline int16_t accumulator_bias[HL_SIZE]{};
        static inline int16_t output_weights[2 * HL_SIZE]{};
        static inline int16_t output_bias{};
    public:


        NNUE() = default;
        void init(Accumulator& acc, const Position& position, Color perspective);
        int32_t forward(const Accumulator& stm_acc, const Accumulator& nstm_acc);
        int32_t forward_avx(const Accumulator& stm_acc, const Accumulator& nstm_acc);
        int calculateIndex(SquareIndex sq, PieceType type, int pieceColor, Color perspective) const;
        void accumulatorAdd(Accumulator& accumulator, size_t index);
        void accumulatorSub(Accumulator& accumulator, size_t index);
        void helperForUpdate(AccumulatorPair& acc, bool turnOn, const Piece& piece, SquareIndex& sq);
        void update(const AccumulatorPair& previouAcc, AccumulatorPair& currentAcc, const Move& move, const Piece& movingPiece, const  Piece& capturedPiece);
        bool weightLoader(const fs::path& path);
};
