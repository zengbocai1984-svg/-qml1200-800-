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
    std::cerr << name << " should not contain: " << needle << std::endl;
    return false;
}

static bool requireOrder(const std::string &name,
                         const std::string &content,
                         const std::string &first,
                         const std::string &second)
{
    const std::string::size_type firstPos = content.find(first);
    const std::string::size_type secondPos = content.find(second);
    if (firstPos != std::string::npos && secondPos != std::string::npos && firstPos < secondPos) {
        return true;
    }
    std::cerr << name << " should order '" << first << "' before '" << second << "'" << std::endl;
    return false;
}

int main()
{
    const std::string appSource = readFile("Common/AppController.cpp");
    bool ok = true;

    ok &= requireContains("AppController.cpp", appSource, "m_currentMeasuredFlow = targetFlow;");
    ok &= requireContains("AppController.cpp", appSource, "m_currentMeasuredFlow = m_currentTargetFlow;");
    ok &= requireContains("AppController.cpp", appSource, "m_currentTargetFlow = targetFlow;");
    ok &= requireNotContains("AppController.cpp", appSource, "measuredFlowFromMotorSpeedMilliRpmCommand");
    ok &= requireNotContains("AppController.cpp", appSource, "m_currentMeasuredFlow = (-actualCommandEquivalentSpeed / static_cast<double>(oneSpeedValue)) * m_volumeTravelLinearSlope;");

    const std::string ats26FunctionStart = "void AppController::executeATS26HardcodedFlowTimeControl";
    const std::string nextFunctionStart = "int AppController::curveSpeedCommandIntervalMs";
    const std::string::size_type ats26Start = appSource.find(ats26FunctionStart);
    const std::string::size_type ats26End = appSource.find(nextFunctionStart, ats26Start);
    if (ats26Start == std::string::npos || ats26End == std::string::npos) {
        std::cerr << "AppController.cpp missing ATS26 hardcoded control function" << std::endl;
        ok = false;
    } else {
        const std::string ats26Function = appSource.substr(ats26Start, ats26End - ats26Start);
        ok &= requireOrder("executeATS26HardcodedFlowTimeControl",
                           ats26Function,
                           "m_currentTargetFlow = targetFlow;",
                           "const double displayTargetFlow = applyPefCorrection(targetFlow);");
    }

    return ok ? 0 : 1;
}
