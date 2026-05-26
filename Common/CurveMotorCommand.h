#ifndef CURVEMOTORCOMMAND_H
#define CURVEMOTORCOMMAND_H

#include <algorithm>
#include <cmath>
#include <cstdint>

inline int16_t calculateCurveMotorSpeedCommand(double correctedTargetFlow, int oneSpeedValue)
{
    const int boundedOneSpeedValue = std::max(0, oneSpeedValue);
    int motorSpeed = static_cast<int>(std::abs(correctedTargetFlow) * boundedOneSpeedValue);
    if (correctedTargetFlow > 0.0) {
        motorSpeed = -motorSpeed;
    }

    motorSpeed = std::max(-32767, std::min(32767, motorSpeed));
    return static_cast<int16_t>(motorSpeed);
}

#endif // CURVEMOTORCOMMAND_H
