#pragma once
#include <cstdint>
#include "../core/position.hpp"

namespace negamax {
    int64_t negamax(Position& position, int depth);
}