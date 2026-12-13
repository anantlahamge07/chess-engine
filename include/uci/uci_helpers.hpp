#include <string>
#include "../core/types.hpp"
#include "../core/position.hpp"
#include <optional>

namespace uciHelpers {
    std::string moveToString(const Move& move);
    std::optional<Move> stringToMove(Position& position, const std::string move);
}
