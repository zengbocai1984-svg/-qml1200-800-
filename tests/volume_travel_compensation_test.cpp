#include "../Common/VolumeTravelCompensation.h"

#include <cmath>
#include <iostream>

namespace {
bool nearlyEqual(double actual, double expected)
{
    return std::fabs(actual - expected) < 0.000001;
}
}

int main()
{
    if (!nearlyEqual(applyVolumeTravelLinearCompensation(31.831, 1.0, 0.0), 31.831)) {
        std::cerr << "default compensation changed travel" << std::endl;
        return 1;
    }

    const double corrected = applyVolumeTravelLinearCompensation(31.831, 0.994, 1.12);
    if (!nearlyEqual(corrected, (31.831 - 1.12) / 0.994)) {
        std::cerr << "linear compensation formula mismatch" << std::endl;
        return 1;
    }

    if (!nearlyEqual(applyVolumeTravelLinearCompensation(0.8, 0.994, 1.12), 0.0)) {
        std::cerr << "negative corrected travel was not clamped" << std::endl;
        return 1;
    }

    if (!nearlyEqual(applyVolumeFlowLinearCompensation(2.0, 0.994), 2.0 / 0.994)) {
        std::cerr << "flow linear compensation formula mismatch" << std::endl;
        return 1;
    }

    if (!nearlyEqual(applyVolumeFlowLinearCompensation(-2.0, 0.994), -2.0 / 0.994)) {
        std::cerr << "negative flow compensation did not preserve direction" << std::endl;
        return 1;
    }

    if (!nearlyEqual(applyVolumeFlowLinearCompensation(2.0, 0.0), 2.0)) {
        std::cerr << "invalid slope changed flow command" << std::endl;
        return 1;
    }

    return 0;
}
