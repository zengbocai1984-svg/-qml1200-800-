#include "../Common/CurveResetPlanner.h"

#include <iostream>

int main()
{
    const int32_t negLimit = 642326451;
    const int32_t posLimit = 642788874;
    const double unitsPerLiter = 653.8816 * 2.1985 * (1000000.0 / (3.14159265358979323846 * 100.0 * 100.0)) / 0.9940;
    const int guardUnits = static_cast<int>(unitsPerLiter * 1.5);

    bool fits = false;
    const CurveMotionExtents ats24Curve9 = {0.91, 3.95};
    const int32_t target = planCurveResetPosition(negLimit, posLimit, ats24Curve9, unitsPerLiter, guardUnits, &fits);

    const int32_t exhaleStop = target - static_cast<int32_t>(ats24Curve9.exhaleLiters * unitsPerLiter);
    const int32_t inhaleStop = target + static_cast<int32_t>(ats24Curve9.inhaleLiters * unitsPerLiter);
    if (!fits || exhaleStop <= negLimit + guardUnits || inhaleStop >= posLimit - guardUnits) {
        std::cerr << "ATS24 curve 9 reset target is not inside guarded limits: target="
                  << target << " exhaleStop=" << exhaleStop << " inhaleStop=" << inhaleStop << std::endl;
        return 1;
    }

    const CurveMotionExtents impossible = {8.0, 8.0};
    const int32_t fallbackTarget = planCurveResetPosition(0, 100, impossible, 20.0, 10, &fits);
    if (fits || fallbackTarget < 10 || fallbackTarget > 90) {
        std::cerr << "planner did not clamp impossible curve target" << std::endl;
        return 1;
    }

    return 0;
}
