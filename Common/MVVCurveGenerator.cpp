#include "MVVCurveGenerator.h"

#include <cmath>
#include <stdexcept>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace
{
const double DEFAULT_MVV_TOTAL_TIME_SECONDS = 12.0;
const int DEFAULT_MVV_CYCLE_COUNT = 6;

struct MVVModeSpec
{
    int mode;
    double minuteVentilationLMin;
    double tidalVolumeLiters;
    double breathsPerMinute;
};

const MVVModeSpec MVV_MODE_SPECS[] = {
    {1, 30.0, 1.0, 30.0},
    {2, 50.0, 1.0, 50.0},
    {3, 60.0, 2.0, 30.0},
    {4, 100.0, 2.0, 50.0},
};

double angularFrequency(const MVVCurveParams &params)
{
    return 2.0 * M_PI * params.breathsPerMinute / 60.0;
}

MVVCurveParams buildModeParams(const MVVModeSpec &spec, int cycleCountOverride)
{
    MVVCurveParams params;
    params.curveNumber = spec.mode;
    params.minuteVentilationLMin = spec.minuteVentilationLMin;
    params.tidalVolumeLiters = spec.tidalVolumeLiters;
    params.breathsPerMinute = spec.breathsPerMinute;
    params.averageFlowLps = params.minuteVentilationLMin / 30.0;
    params.cycleCount = cycleCountOverride > 0 ? cycleCountOverride : DEFAULT_MVV_CYCLE_COUNT;
    params.totalTime = cycleCountOverride > 0
        ? (60.0 / params.breathsPerMinute) * static_cast<double>(params.cycleCount)
        : DEFAULT_MVV_TOTAL_TIME_SECONDS;
    params.peakFlow = params.minuteVentilationLMin * M_PI / 60.0;
    return params;
}
}

MVVCurveParams MVVCurveGenerator::getCurveParams(int curveNumber)
{
    return getCurveParams(curveNumber, 0);
}

MVVCurveParams MVVCurveGenerator::getCurveParams(int curveNumber, int cycleCountOverride)
{
    const MVVModeSpec *spec = nullptr;
    for (const MVVModeSpec &candidate : MVV_MODE_SPECS) {
        if (candidate.mode == curveNumber) {
            spec = &candidate;
            break;
        }
    }
    if (!spec) {
        throw std::invalid_argument("unsupported MVV curve number");
    }
    return buildModeParams(*spec, cycleCountOverride > 0 ? cycleCountOverride : 0);
}

MVVCurveParams MVVCurveGenerator::createCustomParams(double tidalVolumeLiters, double averageFlowLps, int cycleCount)
{
    const double boundedVolume = tidalVolumeLiters > 0.0 ? tidalVolumeLiters : 1.0;
    const double boundedAverageFlow = averageFlowLps > 0.0 ? averageFlowLps : 1.0;
    const int boundedCycleCount = cycleCount > 0 ? cycleCount : DEFAULT_MVV_CYCLE_COUNT;

    MVVCurveParams params;
    params.curveNumber = 0;
    params.tidalVolumeLiters = boundedVolume;
    params.averageFlowLps = boundedAverageFlow;
    params.cycleCount = boundedCycleCount;
    params.breathsPerMinute = 30.0 * boundedAverageFlow / boundedVolume;
    params.minuteVentilationLMin = boundedVolume * params.breathsPerMinute;
    params.peakFlow = boundedAverageFlow * M_PI / 2.0;
    params.totalTime = (2.0 * boundedVolume / boundedAverageFlow) * static_cast<double>(boundedCycleCount);
    return params;
}

double MVVCurveGenerator::calculateFlow(double t, const MVVCurveParams &params)
{
    if (t < 0.0 || t > params.totalTime) {
        return 0.0;
    }
    return params.peakFlow * std::sin(angularFrequency(params) * t);
}

double MVVCurveGenerator::calculateVolume(double t, const MVVCurveParams &params)
{
    if (t <= 0.0) {
        return 0.0;
    }
    const double clampedTime = t > params.totalTime ? params.totalTime : t;
    const double omega = angularFrequency(params);
    if (omega <= 0.0) {
        return 0.0;
    }
    return (params.peakFlow / omega) * (1.0 - std::cos(omega * clampedTime));
}

std::vector<std::pair<double, double> > MVVCurveGenerator::generateFlowTimeData(const MVVCurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;
    if (dt <= 0.0) {
        dt = 0.01;
    }
    for (double t = 0.0; t <= params.totalTime + dt * 0.5; t += dt) {
        data.push_back(std::make_pair(t, calculateFlow(t, params)));
    }
    return data;
}

std::vector<std::pair<double, double> > MVVCurveGenerator::generateFlowVolumeData(const MVVCurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;
    if (dt <= 0.0) {
        dt = 0.01;
    }
    for (double t = 0.0; t <= params.totalTime + dt * 0.5; t += dt) {
        data.push_back(std::make_pair(calculateVolume(t, params), calculateFlow(t, params)));
    }
    return data;
}

std::vector<std::pair<double, double> > MVVCurveGenerator::generateVolumeTimeData(const MVVCurveParams &params, double dt)
{
    std::vector<std::pair<double, double> > data;
    if (dt <= 0.0) {
        dt = 0.01;
    }
    for (double t = 0.0; t <= params.totalTime + dt * 0.5; t += dt) {
        data.push_back(std::make_pair(t, calculateVolume(t, params)));
    }
    return data;
}
