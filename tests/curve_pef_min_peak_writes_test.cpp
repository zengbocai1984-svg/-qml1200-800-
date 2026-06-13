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

    bool ok = true;
    ok &= requireContains("AppController.h", header, "int     m_curvePeakMinCommandWrites;");
    ok &= requireContains("AppController.h", header, "int     m_curvePeakForceWritesRemaining;");
    ok &= requireContains("AppController.h", header, "int readCurvePeakMinCommandWrites(int type, int param) const;");
    ok &= requireContains("AppController.cpp", source, "curve_pef_min_peak_writes_%1_%2");
    ok &= requireContains("AppController.cpp", source, "curve_pef_min_peak_writes");
    ok &= requireContains("AppController.cpp", source, "m_curvePeakForceWritesRemaining = qMax(m_curvePeakForceWritesRemaining, m_curvePeakMinCommandWrites);");
    ok &= requireContains("AppController.cpp", source, "if (m_curvePefPeakFlow <= 0.0)");
    ok &= requireContains("AppController.cpp", source, "if (displayTargetFlow <= 0.0 && !peakHoldActive && !fixedPefWindowActive)");
    ok &= requireContains("AppController.cpp", source, "const bool skipRiseLimit = fixedPefWindowActive && m_curvePefBypassRampInFixedWindow;");
    ok &= requireContains("AppController.cpp", source, "const bool forcePeakCommand = m_curvePeakForceWritesRemaining > 0;");
    ok &= requireContains("AppController.h", header, "bool    m_curvePeakMinCommandWritesActivated;");
    ok &= requireContains("AppController.cpp", source, "if (forcePeakCommand && m_curvePeakForceWritesRemaining > 0)");
    ok &= requireContains("AppController.cpp", source, "minPeakWrites=%11");
    ok &= requireContains("AppController.cpp", source, "remainingPeakForceWrites=%12");
    return ok ? 0 : 1;
}
