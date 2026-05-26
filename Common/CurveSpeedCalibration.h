#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

inline double calculateCurveOneSpeedFromReferenceCylinder(double referenceOneSpeed,
                                                          double referenceCylinderDiameterMm,
                                                          double currentCylinderDiameterMm)
{
    if (referenceOneSpeed <= 0.0 || referenceCylinderDiameterMm <= 0.0 || currentCylinderDiameterMm <= 0.0) {
        return referenceOneSpeed;
    }

    const double diameterRatio = referenceCylinderDiameterMm / currentCylinderDiameterMm;
    return referenceOneSpeed * diameterRatio * diameterRatio;
}

inline uint16_t roundedCurveOneSpeedValue(double oneSpeed)
{
    if (oneSpeed <= 0.0) {
        return 0;
    }

    const long rounded = std::lround(oneSpeed);
    return static_cast<uint16_t>(std::max<long>(1, std::min<long>(32767, rounded)));
}
