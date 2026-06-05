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
    ok &= requireContains("AppController.h", header, "bool isAts26FixedPefWindowActive() const;");
    ok &= requireContains("AppController.cpp", source, "m_curvePefFixedWindowStartTime");
    ok &= requireContains("AppController.cpp", source, "ATS26_FIXED_PEF_WINDOW_SECONDS");
    ok &= requireContains("AppController.cpp", source, "ATS26_FIXED_PEF_MISSED_WINDOW_GRACE_SECONDS");
    ok &= requireContains("AppController.cpp", source, "const double fixedStartTime = m_curvePefFixedWindowStartTime;");
    ok &= requireContains("AppController.cpp", source, "if (m_curvePefPeakHoldUntilTime > 0.0 || m_conditionedPeakFlow > 0.0)");
    ok &= requireContains("AppController.cpp", source, "m_lastPefConditioningTime < fixedStartTime && m_currentTime >= fixedStartTime");
    ok &= requireContains("AppController.cpp", source, "const bool fixedPefWindowActive = isAts26FixedPefWindowActive();");
    ok &= requireContains("AppController.cpp", source, "if (m_curvePefHoldMs > 0 && (displayTargetFlow >= peakThresholdFlow || fixedPefWindowActive))");
    return ok ? 0 : 1;
}
