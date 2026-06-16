#include "../Common/MVVDriftCompensation.h"

#include <cmath>
#include <iostream>

static bool nearly(double actual, double expected, double tolerance)
{
    return std::abs(actual - expected) <= tolerance;
}

int main()
{
    bool ok = true;

    MVVDriftCompensationConfig config;
    config.unitsPerLiter = 100000.0;
    config.positiveLimitDirection = 1;
    config.gainPerSecond = 0.5;
    config.maxBiasFlowLps = 0.20;
    config.deadbandUnits = 500;

    const double exhaleDriftBias = calculateMVVDriftCompensationFlow(1000000, 990000, config);
    if (!nearly(exhaleDriftBias, -0.05, 0.0001)) {
        std::cerr << "exhale-direction drift should add inhalation bias, got "
                  << exhaleDriftBias << std::endl;
        ok = false;
    }

    const double inhaleDriftBias = calculateMVVDriftCompensationFlow(1000000, 1010000, config);
    if (!nearly(inhaleDriftBias, 0.05, 0.0001)) {
        std::cerr << "inhale-direction drift should add exhalation bias, got "
                  << inhaleDriftBias << std::endl;
        ok = false;
    }

    const double deadbandBias = calculateMVVDriftCompensationFlow(1000000, 1000200, config);
    if (!nearly(deadbandBias, 0.0, 0.0001)) {
        std::cerr << "drift inside deadband should not be corrected, got "
                  << deadbandBias << std::endl;
        ok = false;
    }

    const double clampedBias = calculateMVVDriftCompensationFlow(1000000, 1100000, config);
    if (!nearly(clampedBias, 0.20, 0.0001)) {
        std::cerr << "large drift should clamp to max bias, got "
                  << clampedBias << std::endl;
        ok = false;
    }

    const double onPhaseBias = calculateMVVDriftCompensationFlow(1000000, 800000, 2.0, config);
    if (!nearly(onPhaseBias, 0.0, 0.0001)) {
        std::cerr << "normal in-cycle MVV displacement should not be treated as drift, got "
                  << onPhaseBias << std::endl;
        ok = false;
    }

    const double exhalePastExpectedBias = calculateMVVDriftCompensationFlow(1000000, 790000, 2.0, config);
    if (!nearly(exhalePastExpectedBias, -0.05, 0.0001)) {
        std::cerr << "exhale drift beyond the expected phase position should add inhalation bias, got "
                  << exhalePastExpectedBias << std::endl;
        ok = false;
    }

    config.positiveLimitDirection = -1;
    const double reversedAxisBias = calculateMVVDriftCompensationFlow(1000000, 990000, config);
    if (!nearly(reversedAxisBias, 0.05, 0.0001)) {
        std::cerr << "reversed absolute-position axis should reverse bias, got "
                  << reversedAxisBias << std::endl;
        ok = false;
    }

    return ok ? 0 : 1;
}
