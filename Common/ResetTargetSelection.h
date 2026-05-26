#ifndef RESETTARGETSELECTION_H
#define RESETTARGETSELECTION_H

#include <cstdint>

inline int32_t selectCurveResetTarget(bool hasCurveReset,
                                      int32_t curveReset,
                                      bool hasLimits,
                                      int32_t minLimit,
                                      int32_t maxLimit,
                                      bool hasReset,
                                      int32_t reset,
                                      int32_t fallback)
{
    if (hasCurveReset) {
        return curveReset;
    }

    if (hasLimits) {
        return static_cast<int32_t>((static_cast<int64_t>(minLimit) + static_cast<int64_t>(maxLimit)) / 2);
    }

    if (hasReset) {
        return reset;
    }

    return fallback;
}

#endif // RESETTARGETSELECTION_H
