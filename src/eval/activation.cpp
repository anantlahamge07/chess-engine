#include "../../include/eval/activation.hpp"

namespace Activation
{
    int ReLU(int x) {
        return (x > 0) ? x : 0;
    }
    int CReLU(int x, int min, int max) {
        int res = (x <= min) ? min : (x >= max ? max : x);
    }
    int LeakyReLU(int x) {
        return (x < 0) ? 0.01 * x: x;
    }
}
