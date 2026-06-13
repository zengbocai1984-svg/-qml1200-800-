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

static bool requireNotContainsInRange(const std::string &name,
                                      const std::string &content,
                                      const std::string &beginNeedle,
                                      const std::string &endNeedle,
                                      const std::string &needle)
{
    const std::size_t begin = content.find(beginNeedle);
    const std::size_t end = content.find(endNeedle, begin == std::string::npos ? 0 : begin);
    if (begin == std::string::npos || end == std::string::npos || end <= begin) {
        std::cerr << name << " missing range: " << beginNeedle << " -> " << endNeedle << std::endl;
        return false;
    }
    if (content.substr(begin, end - begin).find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " range should not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "void measuredFlowSampled(double time, double flow);");
    ok &= requireContains("AppController.cpp", source, "emit measuredFlowSampled(sampleTime, m_currentMeasuredFlow);");
    ok &= requireContains("AppController.cpp", source, "m_measuredFlowPeakTime = sampleTime;");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "function appendMeasuredFlowSample(sampleTime, flow)");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "function onMeasuredFlowSampled(sampleTime, flow)");
    ok &= requireNotContainsInRange("ATS26DetailPage.qml", ats26,
                                    "function appendMeasuredFlowSample(sampleTime, flow)",
                                    "canvas.requestPaint()",
                                    "nextData.push({ \"x\": currentTime");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "function onMeasuredFlowSampled(sampleTime, flow)");
    ok &= requireContains("C1C13DetailPage.qml", c13, "function onMeasuredFlowSampled(sampleTime, flow)");
    return ok ? 0 : 1;
}
