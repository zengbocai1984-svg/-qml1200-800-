#include "ATS24HardcodedCurves.h"
#include "ATS24CurveGenerator.h" // For accessing standard data/params if needed
#include <cmath>
#include <QtGlobal>
#include <QDebug>

ATS24HardcodedCurves* ATS24HardcodedCurves::s_instance = nullptr;

ATS24HardcodedCurves::ATS24HardcodedCurves()
{
    initializeCurves();
}

ATS24HardcodedCurves* ATS24HardcodedCurves::instance()
{
    if (!s_instance)
    {
        s_instance = new ATS24HardcodedCurves();
    }
    return s_instance;
}

void ATS24HardcodedCurves::initializeCurves()
{
    initializeCurve1();
    initializeCurve5();
    // Initialize other curves as needed
}

void ATS24HardcodedCurves::initializeCurve1()
{
    std::vector<ATS24CurvePoint> points;
    double t = 0.0;
    double dt = 0.01; // High resolution
    double totalTime = 33.0; // ATS24 Curve 1 often goes long

    // Logic replicated from user request:
    // 1. Tidal Breathing: 0 - 10.0s, Sinusoidal, Period 2s, Amp 0.5
    // 2. Deep Inhale: 10.0s - 11.06s (approx), Peak -2.5
    // 3. Blast: 11.1s onwards, typically from standard data

    while (t <= totalTime) {
        double flow = 0.0;

        if (t < 10.0) {
            // Tidal Breathing
            flow = 0.5 * std::sin(3.1415926535 * t);
        }
        else if (t < 11.06) {
            // Deep Inhalation
            double deep_start = 10.0;
            double deep_end = 11.06;
            double peak_inhale = -2.5; 
            double progress = (t - deep_start) / (deep_end - deep_start);
            if (progress < 0) progress = 0;
            if (progress > 1) progress = 1;
            flow = peak_inhale * std::sin(3.1415926535 * progress);
        }
        else if (t < 11.1) {
            // Transition to Blast Start
            // Linear interpolate from 0 (at 11.06) to 0.8 (at 11.1, from standard table)
            double start_val = 0.0;
            double end_val = 0.8;
            double duration = 11.1 - 11.06;
            flow = start_val + (end_val - start_val) * (t - 11.06) / duration;
        }
        else {
            // Blast Phase - Use Standard Generator for now as it contains the complex waveform
            ATS24CurveParams params;
            params.curveNumber = 1; 
            // We assume ATS24CurveGenerator::calculateFlow handles the table lookup correctly for t > 11.1
            // Note: calculateFlow might have our previous edit, but here we call it explicitly.
            // Actually, we want to capture the "Standard" table values here.
            // Since I modified calculateFlow to have the logic, calling it is safe/correct.
            // BUT, infinite recursion risk if calculateFlow calls HardcodedCurves? No, Generator is independent.
            flow = ATS24CurveGenerator::calculateFlow(t, params);
        }

        points.push_back({t, flow});
        t += dt;
    }

    m_curves[1] = points;
    qDebug() << "ATS24HardcodedCurves: Curve 1 initialized, points:" << points.size();
}

void ATS24HardcodedCurves::initializeCurve5()
{
    std::vector<ATS24CurvePoint> points;
    double t = 0.0;
    double dt = 0.01; // High resolution
    double totalTime = 20.0; // Match Curve 5 standard total time

    // Redesigned to match Curve 1 structure:
    // 1. Tidal Breathing (0 - 11.0s): Period 2s, Amp 0.5 (same as Curve 1)
    // 2. Deep Inhale (11.0s - 11.2s): Peak -1.5 L/s at 11.1s
    // 3. Blast (11.95s onwards): PEF 7.54 at 12.45s
    //    Original PEF at 3.3s, so TIME_SHIFT = 12.45 - 3.3 = 9.15
    //    Blast starts: original 2.8s + 9.15 = 11.95s

    const double TIME_SHIFT = 9.15; 

    // Original Curve 5 blast phase data (starting from 2.8s)
    // These are the key points we need for interpolation
    static const std::vector<std::pair<double, double>> blastData = {
        { 2.8, 2.00 },  { 2.9, 4.00 },  { 3.0, 6.00 },
        { 3.1, 7.00 },  { 3.2, 7.40 },  { 3.3, 7.54 },  // PEF at 3.3s
        { 3.4, 7.30 },  { 3.5, 6.80 },
        { 3.6, 6.20 },  { 3.7, 5.70 },  { 3.8, 5.20 },  { 3.9, 4.80 },
        { 4.0, 4.40 },  { 4.1, 4.00 },  { 4.2, 3.70 },  { 4.3, 3.40 },
        { 4.4, 3.10 },  { 4.5, 2.80 },  { 4.6, 2.50 },  { 4.7, 2.30 },
        { 4.8, 2.10 },  { 4.9, 1.90 },  { 5.0, 1.70 },
        { 5.2, 1.50 },  { 5.4, 1.30 },  { 5.6, 1.10 },  { 5.8, 0.90 },
        { 6.0, 0.80 },  { 6.5, 0.60 },  { 7.0, 0.40 },  { 7.5, 0.30 },
        { 8.0, 0.20 },  { 8.5, 0.15 },  { 9.0, 0.10 },  { 9.5, 0.08 },
        { 10.0, 0.06 }, { 15.0, 0.0 }
    };

    while (t <= totalTime) {
        double flow = 0.0;

        if (t < 11.0) {
            // Tidal Breathing - same as Curve 1
            // Period 2s, Amp 0.5, starts with exhalation (positive)
            flow = 0.5 * std::sin(3.1415926535 * t);
        }
        else if (t <= 11.1) {
            // Deep Inhalation Rise (11.0 - 11.1)
            double deep_start = 11.0;
            double deep_end = 11.1;
            double peak_inhale = -1.5; 
            double progress = (t - deep_start) / (deep_end - deep_start);
            if (progress < 0) progress = 0;
            if (progress > 1) progress = 1;
            flow = peak_inhale * std::sin(3.1415926535 * 0.5 * progress);
        }
        else if (t <= 12.28) {
             // Deep Inhalation Recovery (11.1 - 12.28)
             // Smoothly recover from -1.5 to 0
            double deep_start = 11.1;
            double deep_end = 12.28;
            double peak_inhale = -1.5; 
            double progress = (t - deep_start) / (deep_end - deep_start);
            if (progress < 0) progress = 0;
            if (progress > 1) progress = 1;
            flow = peak_inhale * std::cos(3.1415926535 * 0.5 * progress);
        }
        else if (t < 12.45) {
            // Transition to Blast PEF (12.28 - 12.45)
            // Analytic Rise to 7.54 L/s
            double trans_start = 12.28;
            double trans_end = 12.45;
            double target_pef = 7.54;
            double progress = (t - trans_start) / (trans_end - trans_start);
            if (progress < 0) progress = 0;
            if (progress > 1) progress = 1;
            flow = target_pef * std::sin(3.1415926535 * 0.5 * progress);
        }
        else {
            // Blast Phase - direct interpolation from embedded table
            // Table PEF at 3.3s corresponds to t=12.45s
            // Shift = 12.45 - 3.3 = 9.15
            double shiftedTime = t - TIME_SHIFT;
            
            // Find surrounding points and interpolate
            if (shiftedTime <= blastData.front().first) {
                flow = blastData.front().second;
            } else if (shiftedTime >= blastData.back().first) {
                flow = blastData.back().second;
            } else {
                // Linear interpolation
                for (size_t i = 1; i < blastData.size(); ++i) {
                    if (shiftedTime <= blastData[i].first) {
                        double t1 = blastData[i-1].first;
                        double t2 = blastData[i].first;
                        double v1 = blastData[i-1].second;
                        double v2 = blastData[i].second;
                        flow = v1 + (v2 - v1) * (shiftedTime - t1) / (t2 - t1);
                        break;
                    }
                }
            }
        }

        points.push_back({t, flow});
        t += dt;
    }

    m_curves[5] = points;
    qDebug() << "ATS24HardcodedCurves: Curve 5 initialized (Curve 1 style), points:" << points.size();
}

double ATS24HardcodedCurves::getFlow(int curveNumber, double time)
{
    if (m_curves.find(curveNumber) == m_curves.end()) {
        return 0.0;
    }

    const std::vector<ATS24CurvePoint>& points = m_curves[curveNumber];
    if (points.empty()) return 0.0;

    if (time <= points.front().time) return points.front().flow;
    if (time >= points.back().time) return points.back().flow;

    // Binary search
    auto it = std::lower_bound(points.begin(), points.end(), time, 
        [](const ATS24CurvePoint& p, double t) { return p.time < t; });

    if (it == points.begin()) return points.front().flow;

    const ATS24CurvePoint& p2 = *it;
    const ATS24CurvePoint& p1 = *(it - 1);

    double t1 = p1.time;
    double t2 = p2.time;
    double v1 = p1.flow;
    double v2 = p2.flow;

    if (t2 - t1 < 1e-9) return v1;

    // Linear interpolation
    return v1 + (v2 - v1) * (time - t1) / (t2 - t1);
}

bool ATS24HardcodedCurves::hasCurve(int curveNumber)
{
    return m_curves.find(curveNumber) != m_curves.end();
}

double ATS24HardcodedCurves::getTotalTime(int curveNumber)
{
    if (!hasCurve(curveNumber)) return 0.0;
    return m_curves[curveNumber].back().time;
}

std::vector<ATS24CurvePoint> ATS24HardcodedCurves::getCurvePoints(int curveNumber)
{
    if (hasCurve(curveNumber)) {
        return m_curves[curveNumber];
    }
    return {};
}
