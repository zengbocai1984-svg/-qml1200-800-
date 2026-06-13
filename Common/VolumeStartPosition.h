#ifndef VOLUMESTARTPOSITION_H
#define VOLUMESTARTPOSITION_H

#include <algorithm>
#include <cmath>
#include <cstdint>

static const double SAFE_VOLUME_START_LIMIT_MARGIN_MM = 0.0;

inline int volumeExhaleDirectionFromLimits(int32_t positiveLimit,
                                           int32_t negativeLimit)
{
    return negativeLimit >= positiveLimit ? 1 : -1;
}

inline int32_t clampVolumeStartPositionToLimitGuard(int32_t requestedStart,
                                                    int32_t negativeLimit,
                                                    int32_t positiveLimit,
                                                    double encoderUnitsPerMm,
                                                    double travelCorrectionFactor,
                                                    double guardMm,
                                                    bool *clamped)
{
    if (clamped) {
        *clamped = false;
    }

    if (encoderUnitsPerMm <= 0.0 || travelCorrectionFactor <= 0.0 || guardMm <= 0.0) {
        return requestedStart;
    }

    const int direction = volumeExhaleDirectionFromLimits(positiveLimit, negativeLimit);
    const int64_t guardUnits = static_cast<int64_t>(std::llround(guardMm * encoderUnitsPerMm * travelCorrectionFactor));
    const int64_t guardedStart = static_cast<int64_t>(positiveLimit) + static_cast<int64_t>(direction) * guardUnits;
    int64_t adjusted = requestedStart;

    if ((direction > 0 && adjusted < guardedStart) ||
        (direction < 0 && adjusted > guardedStart)) {
        adjusted = guardedStart;
        if (clamped) {
            *clamped = true;
        }
    }

    const int64_t minPosition = std::min<int32_t>(negativeLimit, positiveLimit);
    const int64_t maxPosition = std::max<int32_t>(negativeLimit, positiveLimit);
    adjusted = std::max(minPosition, std::min(maxPosition, adjusted));
    return static_cast<int32_t>(adjusted);
}

#endif // VOLUMESTARTPOSITION_H
