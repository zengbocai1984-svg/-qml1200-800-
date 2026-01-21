#ifndef ATS24_HARDCODED_CURVES_H
#define ATS24_HARDCODED_CURVES_H

#include <vector>
#include <map>
#include <QString>

// Curve data point structure
struct ATS24CurvePoint
{
    double time;  // Time (s)
    double flow;  // Flow (L/s)
};

// ATS24 Hardcoded Curves Class
class ATS24HardcodedCurves
{
public:
    // Get singleton instance
    static ATS24HardcodedCurves* instance();
    
    // Get flow at specific time for a curve (linear interpolation)
    double getFlow(int curveNumber, double time);
    
    // Check if curve exists
    bool hasCurve(int curveNumber);
    
    // Get total time of curve
    double getTotalTime(int curveNumber);
    
    // Get all points for a curve
    std::vector<ATS24CurvePoint> getCurvePoints(int curveNumber);

private:
    ATS24HardcodedCurves();
    
    // Initialize all curves
    void initializeCurves();
    
    // Initialize individual curves
    void initializeCurve1();
    void initializeCurve2();
    void initializeCurve3();
    void initializeCurve5();
    
    // Helper for batch initialization
    void initializeGenericCurve(int curveNumber, double totalTime);
    // Add more curve initializers as needed
    
    // Storage: Curve ID -> Points
    std::map<int, std::vector<ATS24CurvePoint>> m_curves;
    
    static ATS24HardcodedCurves* s_instance;
};

#endif // ATS24_HARDCODED_CURVES_H
