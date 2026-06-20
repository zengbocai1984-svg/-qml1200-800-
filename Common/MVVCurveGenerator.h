#ifndef MVVCURVEGENERATOR_H
#define MVVCURVEGENERATOR_H

#include <utility>
#include <vector>

struct MVVCurveParams
{
    int curveNumber;
    double minuteVentilationLMin;
    double breathsPerMinute;
    double peakFlow;
    double tidalVolumeLiters;
    double averageFlowLps;
    int cycleCount;
    double totalTime;
};

class MVVCurveGenerator
{
public:
    static MVVCurveParams getCurveParams(int curveNumber);
    static MVVCurveParams getCurveParams(int curveNumber, int cycleCountOverride);
    static MVVCurveParams createCustomParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount);
    static double calculateFlow(double t, const MVVCurveParams &params);
    static double calculateVolume(double t, const MVVCurveParams &params);
    static std::vector<std::pair<double, double> > generateFlowTimeData(const MVVCurveParams &params, double dt = 0.01);
    static std::vector<std::pair<double, double> > generateFlowVolumeData(const MVVCurveParams &params, double dt = 0.01);
    static std::vector<std::pair<double, double> > generateVolumeTimeData(const MVVCurveParams &params, double dt = 0.01);
};

#endif // MVVCURVEGENERATOR_H
