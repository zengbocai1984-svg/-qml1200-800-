#include "../Common/ATS26CurveSource.h"

#include <iostream>

int main()
{
    if (!shouldUseATS26HardcodedCurve(26, 26, true)) {
        std::cerr << "ATS26 curve 26 should use hardcoded curve when available" << std::endl;
        return 1;
    }

    if (shouldUseATS26HardcodedCurve(26, 26, false)) {
        std::cerr << "missing hardcoded curve should not be used" << std::endl;
        return 1;
    }

    if (shouldUseATS26HardcodedCurve(24, 26, true)) {
        std::cerr << "non-ATS26 curve should not use ATS26 hardcoded source" << std::endl;
        return 1;
    }

    if (shouldUseATS26HardcodedCurve(26, 27, true)) {
        std::cerr << "out-of-range ATS26 curve should not use hardcoded source" << std::endl;
        return 1;
    }

    return 0;
}
