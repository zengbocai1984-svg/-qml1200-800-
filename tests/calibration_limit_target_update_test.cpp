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
    std::cerr << name << " must not hardcode device value: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "updateDerivedLimitTargetsFromLimits");
    ok &= requireContains("AppController.cpp", source, "limitsChanged");
    ok &= requireContains("AppController.cpp", source, "\"reset_pos\"");
    ok &= requireContains("AppController.cpp", source, "\"curve_reset_pos\"");
    ok &= requireContains("AppController.cpp", source, "\"volume_start_pos\"");
    ok &= requireContains("AppController.cpp", source, "\"volume_start_forward_offset_mm\"");
    ok &= requireContains("AppController.cpp", source, "softwareLimitsChanged");
    ok &= requireContains("AppController.cpp", source, "readPreferredPositionLimitPair(preferredPositiveLimit, preferredNegativeLimit)");
    ok &= requireContains("AppController.cpp", source, "readVolumeStartLimitMarginMm(configPath)");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "loadCalibrationParams()");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "saveNow === undefined || saveNow");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "label: \"容积复位前移\"");
    ok &= requireNotContains("AppController.cpp", source, "657914279");
    ok &= requireNotContains("AppController.cpp", source, "657395337");
    ok &= requireNotContains("AppController.cpp", source, "657654808");
    return ok ? 0 : 1;
}
