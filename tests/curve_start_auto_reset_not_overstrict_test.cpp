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

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string startMarker = "bool AppController::ensureCurveResetPositionBeforeStart";
    const std::string endMarker = "void AppController::setCurveStartResetInProgress";
    const std::size_t start = source.find(startMarker);
    const std::size_t end = source.find(endMarker, start == std::string::npos ? 0 : start);

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "CURVE_START_AUTO_RESET_MIN_ACCEPT_MM = 6.00");
    ok &= requireContains("AppController.cpp", source, "CURVE_RESET_CONFIRM_MAX_ATTEMPTS = 1");
    if (start == std::string::npos || end == std::string::npos || end <= start) {
        std::cerr << "Unable to isolate ensureCurveResetPositionBeforeStart block" << std::endl;
        return 1;
    }
    const std::string block = source.substr(start, end - start);
    ok &= requireContains("ensureCurveResetPositionBeforeStart", block, "autoStartResetToleranceMm");
    ok &= requireContains("ensureCurveResetPositionBeforeStart", block, "qMax(curveStartResetToleranceMm, CURVE_START_AUTO_RESET_MIN_ACCEPT_MM)");
    ok &= requireContains("ensureCurveResetPositionBeforeStart", block, "autoStartResetToleranceMm * unitsPerMm");
    ok &= requireContains("ensureCurveResetPositionBeforeStart", block, "自动复位最终误差");
    ok &= requireNotContains("ensureCurveResetPositionBeforeStart", block, "执行低速二次校正");
    return ok ? 0 : 1;
}
