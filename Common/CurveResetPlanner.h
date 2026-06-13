#ifndef CURVERESETPLANNER_H
#define CURVERESETPLANNER_H

#include <algorithm>
#include <cmath>
#include <cstdint>

struct CurveMotionExtents
{
    double inhaleLiters;
    double exhaleLiters;
};

inline CurveMotionExtents updateCurveMotionExtents(CurveMotionExtents extents, double cumulativeLiters)
{
    extents.inhaleLiters = std::max(extents.inhaleLiters, cumulativeLiters);
    extents.exhaleLiters = std::max(extents.exhaleLiters, -cumulativeLiters);
    return extents;
}

inline int32_t planCurveResetPosition(int32_t minPosition,
                                      int32_t maxPosition,
                                      CurveMotionExtents extents,
                                      double unitsPerLiter,
                                      int guardUnits,
                                      bool *fullyFits = nullptr)
{
    if (maxPosition < minPosition) {
        std::swap(maxPosition, minPosition);
    }

    const double boundedUnitsPerLiter = std::max(1.0, unitsPerLiter);
    const int boundedGuardUnits = std::max(0, guardUnits);
    const int64_t exhaleUnits = static_cast<int64_t>(std::ceil(std::max(0.0, extents.exhaleLiters) * boundedUnitsPerLiter));
    const int64_t inhaleUnits = static_cast<int64_t>(std::ceil(std::max(0.0, extents.inhaleLiters) * boundedUnitsPerLiter));

    const int64_t lower = static_cast<int64_t>(minPosition) + boundedGuardUnits + exhaleUnits;
    const int64_t upper = static_cast<int64_t>(maxPosition) - boundedGuardUnits - inhaleUnits;
    const bool fits = lower <= upper;
    if (fullyFits) {
        *fullyFits = fits;
    }

    const int64_t target = fits ? (lower + upper) / 2 : lower;
    const int64_t clamped = std::max(static_cast<int64_t>(minPosition) + boundedGuardUnits,
                                     std::min(static_cast<int64_t>(maxPosition) - boundedGuardUnits, target));
    return static_cast<int32_t>(clamped);
}

inline int32_t shiftCurveResetTowardPositiveLimit(int32_t resetPosition,
                                                  int32_t minPosition,
                                                  int32_t maxPosition,
                                                  CurveMotionExtents extents,
                                                  double unitsPerLiter,
                                                  int guardUnits,
                                                  int64_t positiveOffsetUnits,
                                                  bool fullyFits)
{
    if (maxPosition < minPosition) {
        std::swap(maxPosition, minPosition);
    }

    const double boundedUnitsPerLiter = std::max(1.0, unitsPerLiter);
    const int boundedGuardUnits = std::max(0, guardUnits);
    const int64_t exhaleUnits = static_cast<int64_t>(std::ceil(std::max(0.0, extents.exhaleLiters) * boundedUnitsPerLiter));
    const int64_t safeLower = static_cast<int64_t>(minPosition) + boundedGuardUnits;
    const int64_t safeUpper = static_cast<int64_t>(maxPosition) - boundedGuardUnits;
    const int64_t lowerBound = fullyFits ? safeLower + exhaleUnits : safeLower;
    const int64_t upperBound = safeUpper;
    const int64_t shifted = static_cast<int64_t>(resetPosition) + std::max<int64_t>(0, positiveOffsetUnits);
    const int64_t clamped = std::max(lowerBound, std::min(upperBound, shifted));
    return static_cast<int32_t>(clamped);
}

#endif // CURVERESETPLANNER_H
