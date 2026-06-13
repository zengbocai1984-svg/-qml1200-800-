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
    ok &= requireContains("AppController.h", header, "bool readCurvePefBypassRampInFixedWindow(int type, int param) const;");
    ok &= requireContains("AppController.h", header, "bool    m_curvePefBypassRampInFixedWindow;");
    ok &= requireContains("AppController.cpp", source, "curve_pef_bypass_ramp_%1_%2");
    ok &= requireContains("AppController.cpp", source, "type == 26 && param == 11");
    ok &= requireContains("AppController.cpp", source, "fixedPefWindowActive && m_curvePefBypassRampInFixedWindow");
    ok &= requireContains("config.ini", config, "curve_pef_bypass_ramp_26_11=false");
    ok &= requireContains("config.ini", config, "curve_pef_ramp_ms_26_11=500");
    ok &= requireContains("config.ini", config, "curve_pef_hold_ms_26_11=350");
    ok &= requireContains("config.ini", config, "curve_pef_hold_after_ramp_26_11=true");
    ok &= requireContains("config.ini", config, "curve_pef_min_peak_writes_26_11=12");
    ok &= requireContains("AppController.cpp", source, "\"curve_reset_inhale_offset_mm\"");
    return ok ? 0 : 1;
}
