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
