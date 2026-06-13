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

static bool requireNotContains(const std::string &name,
                               const std::string &content,
                               const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string config = readFile("config.ini");
    const std::string qml = readFile("qml/pages/CalibrationPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "readCurveResetInhaleOffsetMm(configPath)");
    ok &= requireContains("config.ini", config, "curve_reset_inhale_offset_mm=");
    ok &= requireContains("CalibrationPage.qml", qml, "curveResetInhaleOffsetMm");
    ok &= requireNotContains("AppController.cpp", source, "curve_reset_inhale_offset_mm_%1_%2");
    ok &= requireNotContains("config.ini", config, "curve_reset_inhale_offset_mm_26_11");

    return ok ? 0 : 1;
}
