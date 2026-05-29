#include "../Common/ATS24CurveGenerator.h"

#include <cmath>
#include <iostream>

static double integratePositiveFlow(const ATS24CurveParams& params, double start, double end, double dt)
{
    double volume = 0.0;
    for (double t = start; t < end; t += dt) {
        const double flow = (ATS24CurveGenerator::calculateFlow(t, params)
                             + ATS24CurveGenerator::calculateFlow(t + dt, params)) * 0.5;
        if (flow > 0.0) {
            volume += flow * dt;
        }
    }
    return volume;
}

int main()
{
    const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(9);
    const double transitionStart = 12.28;
    const double oneSecondEnd = transitionStart + 1.0;
    const double fev1 = integratePositiveFlow(params, transitionStart, oneSecondEnd, 0.001);
    const double fvc = integratePositiveFlow(params, transitionStart, params.totalTime, 0.001);

    if (std::fabs(fev1 - params.FEV1) > 0.03 || std::fabs(fvc - params.FVC) > 0.03) {
        std::cerr << "ATS24 curve 9 volume mismatch: FEV1=" << fev1
                  << " expected=" << params.FEV1
                  << ", FVC=" << fvc
                  << " expected=" << params.FVC
                  << std::endl;
        return 1;
    }

    return 0;
}
