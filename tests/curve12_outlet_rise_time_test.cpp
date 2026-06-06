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
    const std::string config = readFile("config.ini");

    bool ok = true;
    ok &= requireContains("config.ini", config, "curve_pef_bypass_ramp_26_12=false");
    ok &= requireContains("config.ini", config, "curve_pef_ramp_ms_26_12=300");
    ok &= requireContains("config.ini", config, "curve_pef_hold_ms_26_12=260");
    ok &= requireContains("config.ini", config, "curve_pef_min_peak_writes_26_12=12");
    return ok ? 0 : 1;
}
