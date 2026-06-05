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

int main()
{
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");

    bool ok = true;
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "function clampManualSpeed");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "function adjustManualSpeed");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "speedValueButton");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "keypad.targetLabel = \"手动速度\"");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "adjustManualSpeed(-10)");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "adjustManualSpeed(10)");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "width: 34; height: 34; radius: 17");
    return ok ? 0 : 1;
}
