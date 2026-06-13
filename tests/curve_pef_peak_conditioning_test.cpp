#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static std::string readFile(const char *path)
{
    std::ifstream file(path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static bool requireContains(const std::string &name, const std::string &content, const std::string &needle)
{
    if (content.find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " missing: " << needle << std::endl;
    return false;
}

static bool requireNotContains(const std::string &name, const std::string &content, const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " should not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");
    const std::string correctionControl = readFile("qml/components/PefCorrectionControl.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "double applyPefPeakConditioning(double displayTargetFlow);");
    ok &= requireContains("AppController.h", header, "void resetPefPeakConditioning(int type, int param);");
    ok &= requireContains("AppController.cpp", source, "curve_pef_hold_ms");
    ok &= requireContains("AppController.cpp", source, "curve_pef_ramp_ms");
    ok &= requireContains("AppController.cpp", source, "curve_pef_hold_threshold_ratio");
    ok &= requireContains("AppController.cpp", source, "DEFAULT_CURVE_PEF_HOLD_MS = 80");
    ok &= requireContains("AppController.cpp", source, "MAX_CURVE_PEF_HOLD_MS = 1000");
    ok &= requireContains("AppController.cpp", source, "DEFAULT_CURVE_PEF_RAMP_MS = 40");
    ok &= requireContains("AppController.cpp", source, "MAX_CURVE_PEF_RAMP_MS = 1000");
    ok &= requireNotContains("AppController.cpp", source, "map[\"curvePefHoldMs\"]");
    ok &= requireNotContains("AppController.cpp", source, "map[\"curvePefRampMs\"]");
    ok &= requireNotContains("AppController.cpp", source, "paramsMap.contains(\"curvePefHoldMs\")");
    ok &= requireNotContains("AppController.cpp", source, "paramsMap.contains(\"curvePefRampMs\")");
    ok &= requireContains("AppController.cpp", source, "resetPefPeakConditioning(type, param)");
    ok &= requireContains("AppController.cpp", source, "const double displayTargetFlow = applyPefCorrection(targetFlow);");
    ok &= requireContains("AppController.cpp", source, "const double conditionedDisplayFlow = applyPefPeakConditioning(displayTargetFlow);");
    ok &= requireContains("AppController.cpp", source, "applyCurveSpeedTravelCorrection(conditionedDisplayFlow)");
    ok &= requireContains("AppController.cpp", source, "m_curvePefPeakHoldUntilTime");
    ok &= requireContains("AppController.cpp", source, "m_lastPefConditioningTime");
    ok &= requireContains("AppController.h", header, "void logPefPeakConditioningSummary(const QString &reason);");
    ok &= requireContains("AppController.cpp", source, "PefConditioningSummary");
    ok &= requireContains("AppController.cpp", source, "m_pefHoldTriggeredSamples");
    ok &= requireContains("AppController.cpp", source, "m_pefRampLimitedSamples");
    ok &= requireContains("AppController.cpp", source, "m_rawPefMaxFlow");
    ok &= requireContains("AppController.cpp", source, "m_conditionedPefMaxFlow");
    ok &= requireContains("AppController.cpp", source, "const double previousPositiveFlow = qMax(0.0, m_conditionedTargetFlow);");
    ok &= requireContains("AppController.cpp", source, "const bool peakHoldActive = m_curvePefHoldMs > 0");
    ok &= requireContains("AppController.cpp", source, "if (displayTargetFlow <= 0.0 && !peakHoldActive && !fixedPefWindowActive)");
    ok &= requireContains("AppController.cpp", source, "conditionedFlow > previousPositiveFlow");
    ok &= requireContains("AppController.cpp", source, "previousPositiveFlow + maxRise");
    ok &= requireContains("AppController.cpp", source, "m_conditionedPeakFlow = qMax(m_conditionedPeakFlow, m_curvePefPeakFlow);");
    ok &= requireNotContains("AppController.h", header, "m_curvePefPeakGuardStartTime");
    ok &= requireNotContains("AppController.cpp", source, "MIN_CURVE_PEF_PEAK_WINDOW_COMMAND_WRITES");
    ok &= requireNotContains("AppController.cpp", source, "MAX_CURVE_PEF_PEAK_GUARD_MS");
    ok &= requireNotContains("AppController.cpp", source, "peakCommandGuardActive");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF保持时间\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF上升时间\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "setCalibrationParam(\"curvePefHoldMs\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "setCalibrationParam(\"curvePefRampMs\"");
    ok &= requireContains("PefCorrectionControl.qml", correctionControl, "text: \"PEF上升时间\"");
    ok &= requireContains("PefCorrectionControl.qml", correctionControl, "text: \"PEF保持时间\"");
    ok &= requireContains("PefCorrectionControl.qml", correctionControl, "appCore.saveCurvePefTiming(root.curveType, root.curveParam, root.rampMs, root.holdMs)");
    return ok ? 0 : 1;
}
