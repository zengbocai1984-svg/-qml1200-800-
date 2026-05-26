#include "../Common/ATS24CurveGenerator.h"

#include <cmath>
#include <iostream>

static double sampleMaxFlow(const ATS24CurveParams& params)
{
    double maxFlow = -1e9;
    const double endTime = params.totalTime + 13.0;
    const int samples = static_cast<int>(std::ceil(endTime / 0.01));

    for (int i = 0; i <= samples; ++i) {
        const double t = i * 0.01;
        const double flow = ATS24CurveGenerator::calculateFlow(t, params);
        if (flow > maxFlow) {
            maxFlow = flow;
        }
    }

    return maxFlow;
}

int main()
{
    for (int curve = 1; curve <= 24; ++curve) {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(curve);
        const double maxFlow = sampleMaxFlow(params);
        const double relativeError = std::fabs(maxFlow / params.FEFmax - 1.0);

        if (maxFlow > params.FEFmax * 1.002 || relativeError > 0.03) {
            std::cerr << "ATS24 curve " << curve
                      << " PEF mismatch: target=" << params.FEFmax
                      << " sampled=" << maxFlow
                      << " error=" << relativeError * 100.0 << "%"
                      << std::endl;
            return 1;
        }
    }

    return 0;
}
