#pragma once
#include <cstdint>
#include "../core/position.hpp"
#include "../movegen/move_generator.hpp"

namespace perft {
    uint64_t perft(Position& position, int depth);
}
