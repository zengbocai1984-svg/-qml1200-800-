#include "../Common/MVVCurveGenerator.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static std::string readFile(const char *path)
{
    std::ifstream file(path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static bool requireContains(const std::string &name,
                            const std::string &content,
                            const std::string &needle)
{
    if (content.find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " missing: " << needle << std::endl;
    return false;
}

static bool nearly(double actual, double expected, double tolerance)
{
    return std::abs(actual - expected) <= tolerance;
}

int main()
{
    bool ok = true;

    struct ExpectedMode {
        int mode;
        double minuteVentilation;
        double tidalVolume;
        double breathsPerMinute;
    };

    const ExpectedMode expectedModes[] = {
        {1, 30.0, 1.0, 30.0},
        {2, 50.0, 1.0, 50.0},
        {3, 60.0, 2.0, 30.0},
        {4, 100.0, 2.0, 50.0},
    };

    for (const ExpectedMode &expected : expectedModes) {
        const MVVCurveParams params = MVVCurveGenerator::getCurveParams(expected.mode);
        const double period = 60.0 / params.breathsPerMinute;
        const double expectedPeakFlow = params.minuteVentilationLMin * M_PI / 60.0;
        if (!nearly(params.minuteVentilationLMin, expected.minuteVentilation, 0.001)
            || !nearly(params.breathsPerMinute, expected.breathsPerMinute, 0.001)
            || !nearly(params.totalTime, 12.0, 0.001)
            || !nearly(params.tidalVolumeLiters, expected.tidalVolume, 0.001)
            || !nearly(params.peakFlow, expectedPeakFlow, 0.001)) {
            std::cerr << "unexpected MVV mode " << expected.mode
                      << ": minute=" << params.minuteVentilationLMin
                      << " bpm=" << params.breathsPerMinute
                      << " total=" << params.totalTime
                      << " peak=" << params.peakFlow
                      << " vt=" << params.tidalVolumeLiters << std::endl;
            ok = false;
        }

        if (!nearly(MVVCurveGenerator::calculateFlow(0.0, params), 0.0, 0.001)
            || !nearly(MVVCurveGenerator::calculateFlow(period * 0.25, params), params.peakFlow, 0.02)
            || !nearly(MVVCurveGenerator::calculateFlow(period * 0.75, params), -params.peakFlow, 0.02)) {
            std::cerr << "MVV sine wave mode " << expected.mode << " does not hit expected peak/trough" << std::endl;
            ok = false;
        }

        double expiredVolume = 0.0;
        const double dt = 0.001;
        for (double t = 0.0; t < params.totalTime; t += dt) {
            const double flow = (MVVCurveGenerator::calculateFlow(t, params)
                                 + MVVCurveGenerator::calculateFlow(t + dt, params)) * 0.5;
            if (flow > 0.0) {
                expiredVolume += flow * dt;
            }
        }
        const double extrapolatedMinuteVolume = expiredVolume * 60.0 / params.totalTime;
        if (!nearly(extrapolatedMinuteVolume, expected.minuteVentilation, 0.5)) {
            std::cerr << "MVV expired minute volume mismatch for mode " << expected.mode
                      << ": " << extrapolatedMinuteVolume << std::endl;
            ok = false;
        }
    }

    const MVVCurveParams standardOverride = MVVCurveGenerator::getCurveParams(2, 6);
    if (standardOverride.cycleCount != 6
        || !nearly(standardOverride.breathsPerMinute, 50.0, 0.001)
        || !nearly(standardOverride.totalTime, 7.2, 0.001)
        || !nearly(standardOverride.minuteVentilationLMin, 50.0, 0.001)) {
        std::cerr << "standard MVV override params mismatch"
                  << ": count=" << standardOverride.cycleCount
                  << " bpm=" << standardOverride.breathsPerMinute
                  << " total=" << standardOverride.totalTime
                  << " mvv=" << standardOverride.minuteVentilationLMin << std::endl;
        ok = false;
    }

    const MVVCurveParams manual = MVVCurveGenerator::createCustomParams(3.0, 1.0, 6);
    if (!nearly(manual.tidalVolumeLiters, 3.0, 0.001)
        || !nearly(manual.averageFlowLps, 1.0, 0.001)
        || manual.cycleCount != 6
        || !nearly(manual.breathsPerMinute, 10.0, 0.001)
        || !nearly(manual.minuteVentilationLMin, 30.0, 0.001)
        || !nearly(manual.peakFlow, M_PI / 2.0, 0.001)
        || !nearly(manual.totalTime, 36.0, 0.001)) {
        std::cerr << "manual MVV params mismatch"
                  << ": vt=" << manual.tidalVolumeLiters
                  << " speed=" << manual.averageFlowLps
                  << " count=" << manual.cycleCount
                  << " bpm=" << manual.breathsPerMinute
                  << " mvv=" << manual.minuteVentilationLMin
                  << " peak=" << manual.peakFlow
                  << " total=" << manual.totalTime << std::endl;
        ok = false;
    }

    double manualExpiredVolume = 0.0;
    const double manualDt = 0.001;
    for (double t = 0.0; t < manual.totalTime; t += manualDt) {
        const double flow = (MVVCurveGenerator::calculateFlow(t, manual)
                             + MVVCurveGenerator::calculateFlow(t + manualDt, manual)) * 0.5;
        if (flow > 0.0) {
            manualExpiredVolume += flow * manualDt;
        }
    }
    if (!nearly(manualExpiredVolume, 18.0, 0.02)) {
        std::cerr << "manual MVV expired volume mismatch: "
                  << manualExpiredVolume << std::endl;
        ok = false;
    }

    const std::string commonPri = readFile("Common/Common.pri");
    const std::string proFile = readFile("Pulmonary.pro");
    const std::string appHeader = readFile("Common/AppController.h");
    const std::string appSource = readFile("Common/AppController.cpp");
    const std::string qrc = readFile("qml.qrc");
    const std::string mainQml = readFile("qml/main.qml");
    const std::string mvvPage = readFile("qml/pages/MVVPage.qml");

    ok &= requireContains("Common.pri", commonPri, "MVVCurveGenerator.h");
    ok &= requireContains("Common.pri", commonPri, "MVVCurveGenerator.cpp");
    ok &= requireContains("Pulmonary.pro", proFile, "Common/MVVCurveGenerator.h");
    ok &= requireContains("Pulmonary.pro", proFile, "Common/MVVCurveGenerator.cpp");
    ok &= requireContains("AppController.h", appHeader, "getMVVPreviewData");
    ok &= requireContains("AppController.h", appHeader, "getMVVCurveParams");
    ok &= requireContains("AppController.h", appHeader, "setStandardMVVCycleCount");
    ok &= requireContains("AppController.h", appHeader, "getManualMVVPreviewData");
    ok &= requireContains("AppController.h", appHeader, "startManualMVV");
    ok &= requireContains("AppController.cpp", appSource, "MVVCurveGenerator::calculateFlow");
    ok &= requireContains("AppController.cpp", appSource, "MVVCurveGenerator::createCustomParams");
    ok &= requireContains("AppController.cpp", appSource, "MVVCurveGenerator::getCurveParams(param, m_standardMvvCycleCountOverride)");
    ok &= requireContains("AppController.cpp", appSource, "const MVVCurveParams params = activeMvvParams(waveIndex + 1);");
    ok &= requireContains("AppController.cpp", appSource, "MVV_SIM_TYPE");
    ok &= requireContains("qml.qrc", qrc, "qml/pages/MVVPage.qml");
    ok &= requireContains("main.qml", mainQml, "text: \"MVV\"");
    ok &= requireContains("main.qml", mainQml, "MVVPage");
    ok &= requireContains("MVVPage.qml", mvvPage, "selectedMode");
    ok &= requireContains("MVVPage.qml", mvvPage, "property int mvvRepeatCount: 2");
    ok &= requireContains("MVVPage.qml", mvvPage, "property var measuredModeCounts: [0, 0, 0, 0]");
    ok &= requireContains("MVVPage.qml", mvvPage, "property int activeRunMode: 0");
    ok &= requireContains("MVVPage.qml", mvvPage, "property bool activeRunManual: false");
    ok &= requireContains("MVVPage.qml", mvvPage, "property bool pendingNextPointRun: false");
    ok &= requireContains("MVVPage.qml", mvvPage, "property bool pendingNextPointResetStarted: false");
    ok &= requireContains("MVVPage.qml", mvvPage, "function measuredCountForMode(mode)");
    ok &= requireContains("MVVPage.qml", mvvPage, "function setMeasuredCountForMode(mode, count)");
    ok &= requireContains("MVVPage.qml", mvvPage, "function resetMeasuredCounts()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function hasIncompleteMeasurementModes()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function nextMeasurementMode()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function recordCompletedMeasurement()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function nextStandardMode()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function selectNextPointAndRun()");
    ok &= requireContains("MVVPage.qml", mvvPage, "function runSelectedModeAfterReset()");
    ok &= requireContains("MVVPage.qml", mvvPage, "id: nextPointRunDelay");
    ok &= requireContains("MVVPage.qml", mvvPage, "onCurveStartResetInProgressChanged");
    ok &= requireContains("MVVPage.qml", mvvPage, "text: page.pendingNextPointRun ? \"复位中\" : \"下一点\"");
    ok &= requireContains("MVVPage.qml", mvvPage, "appCore.startMotor(60, page.selectedMode)");
    ok &= requireContains("MVVPage.qml", mvvPage, "appCore.startManualMVV");
    ok &= requireContains("MVVPage.qml", mvvPage, "manualVolumeLiters");
    ok &= requireContains("MVVPage.qml", mvvPage, "manualSpeedLps");
    ok &= requireContains("MVVPage.qml", mvvPage, "manualCycleCount");
    ok &= requireContains("MVVPage.qml", mvvPage, "appCore.setStandardMVVCycleCount(manualCycleCount)");
    ok &= requireContains("MVVPage.qml", mvvPage, "{ field: \"cycles\", label: \"周期\"");
    ok &= requireContains("MVVPage.qml", mvvPage, "{ field: \"measurements\", label: \"测量次数\"");
    ok &= requireContains("MVVPage.qml", mvvPage, "mvvRepeatCount");
    ok &= requireContains("MVVPage.qml", mvvPage, "displayValue: page.mvvRepeatCount + \"次\"");
    ok &= requireContains("MVVPage.qml", mvvPage, "visible: !!modelData.unit");
    ok &= requireContains("MVVPage.qml", mvvPage, "spacing: modelData.field === \"measurements\" ? 2 : 4");
    ok &= requireContains("MVVPage.qml", mvvPage, "Layout.preferredWidth: modelData.field === \"measurements\" ? 58 : 64");
    ok &= requireContains("MVVPage.qml", mvvPage, "font.pixelSize: modelData.field === \"measurements\" ? 14 : 15");
    ok &= requireContains("MVVPage.qml", mvvPage, "已测");
    ok &= requireContains("MVVPage.qml", mvvPage, "page.measuredCountForMode(modelData.mode) + \"/\" + page.mvvRepeatCount");
    ok &= requireContains("MVVPage.qml", mvvPage, "font.pixelSize: 13");
    ok &= requireContains("MVVPage.qml", mvvPage, "appCore.requestSelectedCurveCalibration(60, page.selectedMode");
    ok &= requireContains("MVVPage.qml", mvvPage, "page.selectNextPointAndRun()");
    ok &= requireContains("MVVPage.qml", mvvPage, "{ mode: 4, label: \"100\" }");
    ok &= requireContains("MVVPage.qml", mvvPage, "PefCorrectionControl");
    ok &= requireContains("MVVPage.qml", mvvPage, "retractActuatorConfirmDialog.open()");
    ok &= requireContains("AppController.cpp",
                           appSource,
                           "const double conditionedDisplayFlow = (type == MVV_SIM_TYPE)");

    return ok ? 0 : 1;
}
