#include "../Common/ATS24CurveGenerator.h"

#include <cmath>
#include <iostream>

struct MeasuredVolume
{
    double fvc;
    double fev1;
};

static MeasuredVolume measureExpirationVolume(const ATS24CurveParams& params, double dt)
{
    const double expirationStart = 12.28;
    MeasuredVolume measured = {0.0, 0.0};

    for (double t = expirationStart; t < params.totalTime; t += dt) {
        const double flow = (ATS24CurveGenerator::calculateFlow(t, params)
                             + ATS24CurveGenerator::calculateFlow(t + dt, params)) * 0.5;
        if (flow <= 0.0) {
            continue;
        }

        measured.fvc += flow * dt;
        if (t < expirationStart + 1.0) {
            measured.fev1 += flow * dt;
        }
    }

    return measured;
}

int main()
{
    for (int curve = 1; curve <= 24; ++curve) {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(curve);
        const MeasuredVolume measured = measureExpirationVolume(params, 0.001);
        if (std::fabs(measured.fvc - params.FVC) > 0.04 ||
            std::fabs(measured.fev1 - params.FEV1) > 0.04) {
            std::cerr << "ATS24 curve " << curve
                      << " volume mismatch: FVC=" << measured.fvc
                      << " expected=" << params.FVC
                      << ", FEV1=" << measured.fev1
                      << " expected=" << params.FEV1
                      << std::endl;
            return 1;
        }
    }

    return 0;
}
