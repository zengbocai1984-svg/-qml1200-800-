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
    const std::string appHeader = readFile("Common/AppController.h");
    const std::string appSource = readFile("Common/AppController.cpp");
    const std::string control = readFile("qml/components/PefCorrectionControl.qml");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", appHeader, "getCurvePefCorrectionFactor(int type, int param)");
    ok &= requireContains("AppController.h", appHeader, "saveCurvePefCorrectionFactor(int type, int param, double factor)");
    ok &= requireContains("AppController.cpp", appSource, "pefCorrectionConfigKey");
    ok &= requireContains("AppController.cpp", appSource, "pef_correction_factor_%1_%2");
    ok &= requireContains("AppController.cpp", appSource, "m_pefCorrectionFactor = readPefCorrectionFactor(type, param)");
    ok &= requireContains("AppController.cpp", appSource, "return targetFlow * m_pefCorrectionFactor;");
    ok &= requireNotContains("AppController.cpp", appSource, "if (targetFlow <= 0.0)");
    ok &= requireContains("AppController.h", appHeader, "saveCurvePefTiming(int type, int param, int rampMs, int holdMs)");
    ok &= requireContains("PefCorrectionControl.qml", control, "property int curveType");
    ok &= requireContains("PefCorrectionControl.qml", control, "property int curveParam");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.getCurvePefCorrectionFactor(root.curveType, root.curveParam)");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.saveCurvePefCorrectionFactor(root.curveType, root.curveParam, root.correctionFactor)");
    ok &= requireContains("PefCorrectionControl.qml", control, "appCore.saveCurvePefTiming(root.curveType, root.curveParam, root.rampMs, root.holdMs)");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "curveType: 24");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "curveParam: detailPage.waveIndex + 1");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "curveType: 26");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "curveParam: detailPage.waveIndex + 1");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "curveType: 13");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "curveParam: detailPage.waveIndex + 1");
    return ok ? 0 : 1;
}
