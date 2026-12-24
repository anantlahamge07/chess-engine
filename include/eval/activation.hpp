#pragma once

namespace Activation
{
    int ReLU(int x);
    int CReLU(int x, int min, int max);
    int LeakyReLU(int x);
}
