#ifndef MVVDRIFTCOMPENSATION_H
#define MVVDRIFTCOMPENSATION_H

#include <algorithm>
#include <cmath>
#include <cstdint>

struct MVVDriftCompensationConfig
{
    double unitsPerLiter = 0.0;
    int positiveLimitDirection = 1;
    double gainPerSecond = 0.0;
    double maxBiasFlowLps = 0.0;
    int deadbandUnits = 0;
};

inline double calculateMVVDriftCompensationFlow(int32_t originPosition,
                                                int32_t currentPosition,
                                                double expectedDisplacementLiters,
                                                const MVVDriftCompensationConfig &config)
{
    if (config.unitsPerLiter <= 0.0 || config.gainPerSecond <= 0.0 || config.maxBiasFlowLps <= 0.0) {
        return 0.0;
    }

    const int axisDirection = config.positiveLimitDirection >= 0 ? 1 : -1;
    const int64_t expectedOffsetUnits = static_cast<int64_t>(
        std::llround(std::max(0.0, expectedDisplacementLiters) * config.unitsPerLiter));
    const int64_t expectedPosition = static_cast<int64_t>(originPosition)
                                     - expectedOffsetUnits * static_cast<int64_t>(axisDirection);
    const int64_t signedErrorUnits = (static_cast<int64_t>(currentPosition) - expectedPosition) * axisDirection;
    if (std::llabs(signedErrorUnits) <= static_cast<int64_t>(std::max(0, config.deadbandUnits))) {
        return 0.0;
    }

    const double driftLiters = static_cast<double>(signedErrorUnits) / config.unitsPerLiter;
    const double rawBias = driftLiters * config.gainPerSecond;
    return std::max(-config.maxBiasFlowLps, std::min(config.maxBiasFlowLps, rawBias));
}

inline double calculateMVVDriftCompensationFlow(int32_t originPosition,
                                                int32_t currentPosition,
                                                const MVVDriftCompensationConfig &config)
{
    return calculateMVVDriftCompensationFlow(originPosition, currentPosition, 0.0, config);
}

#endif // MVVDRIFTCOMPENSATION_H
