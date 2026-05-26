#include "../Common/CurveMotorCommand.h"

#include <cstdint>
#include <iostream>

int main()
{
    if (calculateCurveMotorSpeedCommand(2.0, 100) != -200) {
        std::cerr << "positive flow should command negative motor speed for current cylinder direction" << std::endl;
        return 1;
    }

    if (calculateCurveMotorSpeedCommand(-1.5, 100) != 150) {
        std::cerr << "negative flow should command positive motor speed for current cylinder direction" << std::endl;
        return 1;
    }

    if (calculateCurveMotorSpeedCommand(400.0, 100) != -32767) {
        std::cerr << "positive saturated command mismatch" << std::endl;
        return 1;
    }

    if (calculateCurveMotorSpeedCommand(-400.0, 100) != 32767) {
        std::cerr << "negative saturated command mismatch" << std::endl;
        return 1;
    }

    return 0;
}
