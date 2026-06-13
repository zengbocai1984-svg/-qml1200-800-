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
    std::cerr << name << " should not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "double  m_curvePefFixedWindowStartTime;");
    ok &= requireContains("AppController.h", header, "double estimateCurvePefPeakTime(int type, int param) const;");
    ok &= requireContains("AppController.h", header, "double readCurvePefFixedWindowStartTime(int type, int param, double estimatedPeakTime) const;");
    ok &= requireContains("AppController.cpp", source, "curve_pef_fixed_start_s_%1_%2");
    ok &= requireContains("AppController.cpp", source, "m_curvePefFixedWindowStartTime = readCurvePefFixedWindowStartTime(type, param, estimateCurvePefPeakTime(type, param));");
    ok &= requireContains("AppController.cpp", source, "const double fixedStartTime = m_curvePefFixedWindowStartTime;");
    ok &= requireContains("AppController.cpp", source, "if (flow > peakFlow)");
    ok &= requireNotContains("AppController.cpp", source, "const double correctedFlow = applyPefCorrection(flow);");
    ok &= requireNotContains("AppController.cpp", source, "ATS26_11_FIXED_PEF_START_TIME");
    ok &= requireNotContains("AppController.cpp", source, "ATS26_12_FIXED_PEF_START_TIME");
    return ok ? 0 : 1;
}
