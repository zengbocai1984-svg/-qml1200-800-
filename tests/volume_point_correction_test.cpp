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
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

static bool requireCountAtLeast(const std::string &name, const std::string &content, const std::string &needle, int minCount)
{
    int count = 0;
    std::string::size_type pos = 0;
    while ((pos = content.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    if (count >= minCount) {
        return true;
    }
    std::cerr << name << " expected at least " << minCount << " occurrences of " << needle
              << ", got " << count << std::endl;
    return false;
}

int main()
{
    const std::string appHeader = readFile("Common/AppController.h");
    const std::string appSource = readFile("Common/AppController.cpp");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", appHeader, "getVolumeTravelCorrectionFactor(double volumeLiters) const");
    ok &= requireContains("AppController.h", appHeader, "saveVolumeTravelCorrectionFactor(double volumeLiters, double factor)");
    ok &= requireContains("AppController.cpp", appSource, "volumeTravelCorrectionConfigKey");
    ok &= requireContains("AppController.cpp", appSource, "volume_travel_correction_factor_%1l");
    ok &= requireContains("AppController.cpp", appSource, "readVolumeTravelCorrectionFactor(volumeLiters)");
    ok &= requireContains("AppController.cpp", appSource, "setConfigItem(\"/config.ini\", \"Calibration\", volumeTravelCorrectionConfigKey(volumeLiters)");
    ok &= requireContains("AppController.cpp", appSource, "return DEFAULT_VOLUME_TRAVEL_CORRECTION_FACTOR;");
    ok &= requireNotContains("AppController.cpp", appSource, "const double globalFactor = getConfigItem(\"/config.ini\", \"Calibration\", \"volume_travel_correction_factor\")");

    ok &= requireContains("ATS24DetailPage.qml", ats24, "property var calibrationPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "property var calibrationPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "property var calibrationPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]");

    ok &= requireCountAtLeast("ATS24DetailPage.qml", ats24, "\"修正系数\"", 1);
    ok &= requireCountAtLeast("ATS26DetailPage.qml", ats26, "\"修正系数\"", 1);
    ok &= requireCountAtLeast("C1C13DetailPage.qml", c1c13, "\"修正系数\"", 1);
    ok &= requireCountAtLeast("ATS24DetailPage.qml", ats24, "appCore.getVolumeTravelCorrectionFactor(volumeValue)", 1);
    ok &= requireCountAtLeast("ATS26DetailPage.qml", ats26, "appCore.getVolumeTravelCorrectionFactor(volumeValue)", 1);
    ok &= requireCountAtLeast("C1C13DetailPage.qml", c1c13, "appCore.getVolumeTravelCorrectionFactor(volumeValue)", 1);
    ok &= requireCountAtLeast("ATS24DetailPage.qml", ats24, "appCore.saveVolumeTravelCorrectionFactor(parent.volumeValue", 1);
    ok &= requireCountAtLeast("ATS26DetailPage.qml", ats26, "appCore.saveVolumeTravelCorrectionFactor(parent.volumeValue", 1);
    ok &= requireCountAtLeast("C1C13DetailPage.qml", c1c13, "appCore.saveVolumeTravelCorrectionFactor(parent.volumeValue", 1);

    return ok ? 0 : 1;
}
