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

    const int32_t curve12CorrectedMilliRpm = calculateCurveMotorSpeedMilliRpmCommand(10.684 * 2.5, 439);
    if (curve12CorrectedMilliRpm >= -9000000 || curve12CorrectedMilliRpm != -11725690) {
        std::cerr << "curve12 corrected PEF command should not be clipped at 9000rpm, got "
                  << curve12CorrectedMilliRpm << std::endl;
        return 1;
    }

    const int32_t saturatedMilliRpm = calculateCurveMotorSpeedMilliRpmCommand(1000.0, 1000);
    if (saturatedMilliRpm != -CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM) {
        std::cerr << "milli-rpm saturated command mismatch" << std::endl;
        return 1;
    }

    return 0;
}
