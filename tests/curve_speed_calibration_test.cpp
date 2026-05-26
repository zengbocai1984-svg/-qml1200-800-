#include "../Common/CurveSpeedCalibration.h"

#include <cmath>
#include <iostream>

static bool nearlyEqual(double a, double b, double tolerance)
{
    return std::fabs(a - b) <= tolerance;
}

int main()
{
    const double derived = calculateCurveOneSpeedFromReferenceCylinder(195.0, 300.0, 200.0);
    if (!nearlyEqual(derived, 438.75, 0.001)) {
        std::cerr << "reference cylinder speed scaling mismatch: " << derived << std::endl;
        return 1;
    }

    if (roundedCurveOneSpeedValue(derived) != 439) {
        std::cerr << "rounded one speed mismatch" << std::endl;
        return 1;
    }

    if (roundedCurveOneSpeedValue(calculateCurveOneSpeedFromReferenceCylinder(195.0, 300.0, 300.0)) != 195) {
        std::cerr << "reference cylinder should keep original one speed" << std::endl;
        return 1;
    }

    return 0;
}
