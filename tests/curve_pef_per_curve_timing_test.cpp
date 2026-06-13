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
    const std::string source = readFile("Common/AppController.cpp");
    const std::string header = readFile("Common/AppController.h");
    const std::string control = readFile("qml/components/PefCorrectionControl.qml");
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "curvePefTimingConfigKey");
    ok &= requireContains("AppController.cpp", source, "curve_pef_hold_ms_%1_%2");
    ok &= requireContains("AppController.cpp", source, "curve_pef_ramp_ms_%1_%2");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(\"curve_pef_hold_ms\"");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(\"curve_pef_ramp_ms\"");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(QStringLiteral(\"curve_pef_hold_ms\"),");
    ok &= requireContains("AppController.h", header, "getCurvePefHoldMs(int type, int param) const");
    ok &= requireContains("AppController.h", header, "getCurvePefRampMs(int type, int param) const");
    ok &= requireContains("AppController.h", header, "saveCurvePefTiming(int type, int param, int rampMs, int holdMs)");
    ok &= requireContains("AppController.cpp", source, "curvePefTimingConfigKey(QStringLiteral(\"curve_pef_hold_ms\"), type, param)");
    ok &= requireContains("AppController.cpp", source, "curvePefTimingConfigKey(QStringLiteral(\"curve_pef_ramp_ms\"), type, param)");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.getCurvePefRampMs(root.curveType, root.curveParam)");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.getCurvePefHoldMs(root.curveType, root.curveParam)");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.saveCurvePefTiming(root.curveType, root.curveParam, root.rampMs, root.holdMs)");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF保持时间\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF上升时间\"");
    return ok ? 0 : 1;
}
