#include "../Common/CurveResetPlanner.h"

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
    bool ok = true;

    const CurveMotionExtents extents = {1.0, 2.0};
    bool fits = false;
    const int32_t planned = planCurveResetPosition(0, 1000, extents, 100.0, 50, &fits);
    const int32_t shifted = shiftCurveResetTowardPositiveLimit(planned, 0, 1000, extents, 100.0, 50, 100, fits);
    if (!fits || planned != 550 || shifted != 650) {
        std::cerr << "positive offset did not shift reset toward positive limit: planned="
                  << planned << " shifted=" << shifted << " fits=" << fits << std::endl;
        ok = false;
    }

    const int32_t clamped = shiftCurveResetTowardPositiveLimit(planned, 0, 1000, extents, 100.0, 50, 10000, fits);
    if (clamped != 950) {
        std::cerr << "positive offset did not clamp to guarded positive limit: " << clamped << std::endl;
        ok = false;
    }

    const std::string app = readFile("Common/AppController.cpp");
    const std::string qml = readFile("qml/pages/CalibrationPage.qml");
    const std::string config = readFile("config.ini");

    ok &= requireContains("AppController.cpp", app, "DEFAULT_CURVE_RESET_INHALE_OFFSET_MM = 20.0");
    ok &= requireContains("AppController.cpp", app, "\"curve_reset_inhale_offset_mm\"");
    ok &= requireContains("AppController.cpp", app, "curveResetInhaleOffsetMm");
    ok &= requireContains("CalibrationPage.qml", qml, "curveResetInhaleOffsetMm");
    ok &= requireContains("CalibrationPage.qml", qml, "曲线复位前移");
    ok &= requireContains("config.ini", config, "curve_reset_inhale_offset_mm=20.0");

    return ok ? 0 : 1;
}
