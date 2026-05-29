#include "../Common/C1C13CurveGenerator.h"

#include <cmath>
#include <iostream>

struct C1C13Measured
{
    double fvc;
    double fev1;
    double pef;
};

static C1C13Measured measureC1C13(const C1C13CurveParams& params, double dt)
{
    C1C13Measured measured = {0.0, 0.0, 0.0};

    for (double t = 0.0; t < params.totalTime; t += dt) {
        const double f1 = C1C13CurveGenerator::calculateFlow(t, params);
        const double f2 = C1C13CurveGenerator::calculateFlow(t + dt, params);
        const double flow = (f1 + f2) * 0.5;

        measured.pef = std::max(measured.pef, std::max(f1, f2));
        measured.fvc += flow * dt;
        if (t < 1.0) {
            measured.fev1 += flow * dt;
        }
    }

    return measured;
}

int main()
{
    for (int curve = 1; curve <= 13; ++curve) {
        const C1C13CurveParams params = C1C13CurveGenerator::getCurveParams(curve);
        const C1C13Measured measured = measureC1C13(params, 0.001);

        if (std::fabs(measured.fvc - params.FVC) > 0.03 ||
            std::fabs(measured.fev1 - params.FEV1) > 0.03 ||
            std::fabs(measured.pef - params.PEF) > 0.02) {
            std::cerr << "C1-C13 curve " << curve
                      << " mismatch: FVC=" << measured.fvc
                      << " expected=" << params.FVC
                      << ", FEV1=" << measured.fev1
                      << " expected=" << params.FEV1
                      << ", PEF=" << measured.pef
                      << " expected=" << params.PEF
                      << std::endl;
            return 1;
        }
    }

    return 0;
}
