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
    const std::string startMarker = "bool AppController::moveMotorToAbsolutePosition";
    const std::string endMarker = "bool AppController::ensureCurveResetPositionBeforeStart";
    const std::string::size_type start = source.find(startMarker);
    const std::string::size_type end = source.find(endMarker, start);

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "DEFAULT_CURVE_START_RESET_TOLERANCE_MM = 3.00");
    ok &= requireContains("AppController.cpp", source, "MAX_CURVE_START_RESET_TOLERANCE_MM = 10.00");
    ok &= requireContains("config.ini", config, "curve_start_reset_tolerance_mm=3.0");

    if (start == std::string::npos || end == std::string::npos || end <= start) {
        std::cerr << "Unable to isolate moveMotorToAbsolutePosition block" << std::endl;
        return 1;
    }
    const std::string block = source.substr(start, end - start);
    ok &= requireContains("moveMotorToAbsolutePosition", block, "readPreferredPositionLimitPair");
    ok &= requireNotContains("moveMotorToAbsolutePosition", block, "getConfigItem(\"/config.ini\", \"Calibration\", \"pos_limit\")");
    ok &= requireNotContains("moveMotorToAbsolutePosition", block, "getConfigItem(\"/config.ini\", \"Calibration\", \"neg_limit\")");

    return ok ? 0 : 1;
}
