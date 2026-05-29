#include "../Common/ATS24CurveGenerator.h"

#include <cmath>
#include <iostream>

struct ExpectedAts24Params
{
    int curve;
    double fvc;
    double fev1;
    double pef;
    double fef2575;
};

static bool nearlyEqual(double actual, double expected)
{
    return std::fabs(actual - expected) <= 0.005;
}

int main()
{
    const ExpectedAts24Params expected[] = {
        { 1, 6.00, 4.24, 6.49, 3.37 },
        { 2, 5.00, 4.57, 9.87, 5.47 },
        { 3, 3.50, 1.18, 1.38, 0.66 },
        { 4, 1.50, 1.37, 2.96, 1.64 },
        { 5, 5.13, 3.86, 7.54, 3.16 },
        { 6, 4.01, 3.03, 5.07, 2.53 },
        { 7, 3.17, 2.52, 4.75, 2.33 },
        { 8, 2.00, 1.62, 3.45, 1.82 },
        { 9, 4.85, 3.77, 7.78, 3.31 },
        { 10, 3.84, 3.03, 4.64, 2.83 },
        { 11, 2.74, 1.81, 3.71, 1.26 },
        { 12, 2.00, 1.62, 3.81, 1.75 },
        { 13, 4.90, 3.82, 5.20, 3.62 },
        { 14, 3.78, 3.04, 4.36, 3.06 },
        { 15, 5.94, 5.29, 12.12, 5.86 },
        { 16, 5.46, 3.88, 7.39, 2.85 },
        { 17, 5.85, 2.60, 5.26, 1.15 },
        { 18, 4.34, 3.14, 7.52, 2.31 },
        { 19, 3.94, 2.51, 5.41, 1.12 },
        { 20, 2.88, 2.56, 5.82, 2.61 },
        { 21, 4.48, 3.54, 9.40, 3.23 },
        { 22, 3.86, 2.81, 5.05, 2.16 },
        { 23, 3.42, 1.36, 2.87, 0.53 },
        { 24, 1.24, 0.92, 2.10, 0.70 },
    };

    for (const ExpectedAts24Params &row : expected) {
        const ATS24CurveParams params = ATS24CurveGenerator::getCurveParams(row.curve);
        if (!nearlyEqual(params.FVC, row.fvc) ||
            !nearlyEqual(params.FEV1, row.fev1) ||
            !nearlyEqual(params.FEFmax, row.pef) ||
            !nearlyEqual(params.FEF2575, row.fef2575)) {
            std::cerr << "ATS24 curve " << row.curve << " standard params mismatch: "
                      << "FVC=" << params.FVC << " expected=" << row.fvc
                      << ", FEV1=" << params.FEV1 << " expected=" << row.fev1
                      << ", PEF=" << params.FEFmax << " expected=" << row.pef
                      << ", FEF25-75=" << params.FEF2575 << " expected=" << row.fef2575
                      << std::endl;
            return 1;
        }
    }

    return 0;
}
