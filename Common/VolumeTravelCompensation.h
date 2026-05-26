#ifndef VOLUMETRAVELCOMPENSATION_H
#define VOLUMETRAVELCOMPENSATION_H

#include <algorithm>

inline double applyVolumeTravelLinearCompensation(double expectedTravelMm, double measuredSlope, double measuredOffsetMm)
{
    if (expectedTravelMm <= 0.0 || measuredSlope <= 0.0) {
        return 0.0;
    }

    const double correctedTravelMm = (expectedTravelMm - measuredOffsetMm) / measuredSlope;
    return std::max(0.0, correctedTravelMm);
}

#endif // VOLUMETRAVELCOMPENSATION_H
