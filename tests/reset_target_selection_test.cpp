#include "../Common/ResetTargetSelection.h"

#include <iostream>

int main()
{
    if (selectCurveResetTarget(true, 100, true, 0, 200, true, 50, 10) != 100) {
        std::cerr << "configured curve reset target was not preferred" << std::endl;
        return 1;
    }

    if (selectCurveResetTarget(false, 0, true, 100, 300, true, 50, 10) != 200) {
        std::cerr << "limit midpoint was not used as curve reset fallback" << std::endl;
        return 1;
    }

    if (selectCurveResetTarget(false, 0, false, 0, 0, true, 50, 10) != 50) {
        std::cerr << "reset_pos fallback was not used" << std::endl;
        return 1;
    }

    if (selectCurveResetTarget(false, 0, false, 0, 0, false, 0, 10) != 10) {
        std::cerr << "default fallback was not used" << std::endl;
        return 1;
    }

    return 0;
}
