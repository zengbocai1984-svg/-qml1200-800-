#include "../Common/ATS26CurveGenerator.h"

#include <cmath>
#include <iostream>

struct ATS26Measured
{
    double fev1;
    double pef;
};

static ATS26Measured measureATS26(ATS26CurveGenerator& generator, int curve, double dt)
{
    const double expirationStart = generator.getExpirationStartTime(curve);
    ATS26Measured measured = {0.0, 0.0};

    for (double t = expirationStart; t < expirationStart + 1.0; t += dt) {
        const double f1 = generator.calculateFlow(curve, t);
        const double f2 = generator.calculateFlow(curve, t + dt);
        const double flow = (f1 + f2) * 0.5;

        measured.pef = std::max(measured.pef, std::max(f1, f2));
        measured.fev1 += flow * dt;
    }

    return measured;
}

int main()
{
    ATS26CurveGenerator generator;

    for (int curve = 1; curve <= 26; ++curve) {
        const CurveParamsATS26 params = generator.getCurveParams(curve);
        const ATS26Measured measured = measureATS26(generator, curve, 0.001);

        if (std::fabs(measured.fev1 - params.FEV1) > 0.03 ||
            std::fabs(measured.pef - params.PEF) > 0.02) {
            std::cerr << "ATS26 curve " << curve
                      << " mismatch: FEV1=" << measured.fev1
                      << " expected=" << params.FEV1
                      << ", PEF=" << measured.pef
                      << " expected=" << params.PEF
                      << std::endl;
            return 1;
        }
    }

    return 0;
}
