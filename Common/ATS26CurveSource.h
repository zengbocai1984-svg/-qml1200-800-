#ifndef ATS26CURVESOURCE_H
#define ATS26CURVESOURCE_H

inline bool shouldUseATS26HardcodedCurve(int simType, int curveIndex, bool hardcodedCurveExists)
{
    return simType == 26 && curveIndex >= 1 && curveIndex <= 26 && hardcodedCurveExists;
}

#endif // ATS26CURVESOURCE_H
