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
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "curvePefTimingConfigKey");
    ok &= requireContains("AppController.cpp", source, "curve_pef_hold_ms_%1_%2");
    ok &= requireContains("AppController.cpp", source, "curve_pef_ramp_ms_%1_%2");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(\"curve_pef_hold_ms\"");
    ok &= requireContains("AppController.cpp", source, "readCurvePefTimingMs(\"curve_pef_ramp_ms\"");
    return ok ? 0 : 1;
}
