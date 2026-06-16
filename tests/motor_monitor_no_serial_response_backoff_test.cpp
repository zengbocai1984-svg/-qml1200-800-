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

static bool requireContainsInRange(const std::string &name,
                                   const std::string &content,
                                   const std::string &beginNeedle,
                                   const std::string &needle)
{
    const std::size_t begin = content.find(beginNeedle);
    if (begin == std::string::npos) {
        std::cerr << name << " missing range start: " << beginNeedle << std::endl;
        return false;
    }
    if (content.substr(begin).find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " range missing: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string header = readFile("Common/MotorController.h");
    const std::string source = readFile("Common/MotorController.cpp");

    bool ok = true;
    ok &= requireContains("MotorController.h", header, "m_monitorCommunicationFailureCount");
    ok &= requireContains("MotorController.cpp", source, "MONITOR_READ_TIMEOUT_MS");
    ok &= requireContains("MotorController.cpp", source, "MONITOR_BACKOFF_INTERVAL_MS");
    ok &= requireContains("MotorController.cpp", source, "recordMonitorCommunicationFailure");
    ok &= requireContains("MotorController.cpp", source, "recordMonitorCommunicationSuccess");
    ok &= requireContainsInRange("MotorController.cpp",
                                 source,
                                 "void MotorController::monitorMotorStatus ()",
                                 "getCurrentSpeedRpmFast (MONITOR_READ_TIMEOUT_MS");
    ok &= requireContainsInRange("MotorController.cpp",
                                 source,
                                 "void MotorController::monitorMotorStatus ()",
                                 "readMotorStatus (0x0B, 0x05, 1, MONITOR_READ_TIMEOUT_MS");
    ok &= requireContainsInRange("MotorController.cpp",
                                 source,
                                 "void MotorController::monitorMotorStatus ()",
                                 "return;");
    return ok ? 0 : 1;
}
