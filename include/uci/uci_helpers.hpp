#include <string>
#include "../core/types.hpp"

namespace uciHelpers {
    std::string moveToString(const Move& move);
    Move stringToMove(const std::string move);
}
