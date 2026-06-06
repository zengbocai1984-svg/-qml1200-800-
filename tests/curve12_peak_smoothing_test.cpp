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
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");
    const std::string config = readFile("config.ini");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "bool    m_curvePefHoldAfterRamp;");
    ok &= requireContains("AppController.h", header, "int     m_curvePefFallMs;");
    ok &= requireContains("AppController.h", header, "bool readCurvePefHoldAfterRamp(int type, int param) const;");
    ok &= requireContains("AppController.cpp", source, "curve_pef_hold_after_ramp_%1_%2");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(\"curve_pef_fall_ms\"");
    ok &= requireContains("AppController.cpp", source, "const double holdDelaySeconds = m_curvePefHoldAfterRamp");
    ok &= requireContains("AppController.cpp", source, "const double maxFall = m_curvePefPeakFlow * dt / (static_cast<double>(m_curvePefFallMs) / 1000.0);");
    ok &= requireContains("config.ini", config, "curve_pef_bypass_ramp_26_12=false");
    ok &= requireContains("config.ini", config, "curve_pef_ramp_ms_26_12=300");
    return ok ? 0 : 1;
}
