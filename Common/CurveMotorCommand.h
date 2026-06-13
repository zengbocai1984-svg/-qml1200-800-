#ifndef CURVEMOTORCOMMAND_H
#define CURVEMOTORCOMMAND_H

#include <algorithm>
#include <cmath>
#include <cstdint>

constexpr int32_t CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM = 32767000;

inline int16_t calculateCurveMotorSpeedCommand(double correctedTargetFlow, int oneSpeedValue)
{
    const int boundedOneSpeedValue = std::max(0, oneSpeedValue);
    int motorSpeed = static_cast<int>(std::lround(std::abs(correctedTargetFlow) * boundedOneSpeedValue));
    if (correctedTargetFlow > 0.0) {
        motorSpeed = -motorSpeed;
    }

    motorSpeed = std::max(-32767, std::min(32767, motorSpeed));
    return static_cast<int16_t>(motorSpeed);
}

inline int32_t calculateCurveMotorSpeedMilliRpmCommand(double correctedTargetFlow, int oneSpeedValue)
{
    const int boundedOneSpeedValue = std::max(0, oneSpeedValue);
    int32_t motorSpeed = static_cast<int32_t>(std::lround(std::abs(correctedTargetFlow) * boundedOneSpeedValue * 1000.0));
    if (correctedTargetFlow > 0.0) {
        motorSpeed = -motorSpeed;
    }

    motorSpeed = std::max<int32_t>(-CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM,
                                   std::min<int32_t>(CURVE_MOTOR_SPEED_COMMAND_MAX_MILLI_RPM, motorSpeed));
    return motorSpeed;
}

#endif // CURVEMOTORCOMMAND_H
