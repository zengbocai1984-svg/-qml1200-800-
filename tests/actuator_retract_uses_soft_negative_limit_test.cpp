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

static bool requireContainsInRange(const std::string &name,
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
    if (content.substr(begin, end - begin).find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " range missing: " << needle << std::endl;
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
    std::cerr << name << " range must not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string begin = "bool AppController::moveMotorToReverseLimitBeforeActuatorRetract()";
    const std::string end = "bool AppController::shouldUseATS26HardcodedControl() const";

    bool ok = true;
    ok &= requireContainsInRange("AppController.cpp", source, begin, end, "readPreferredPositionLimitPair");
    ok &= requireContainsInRange("AppController.cpp", source, begin, end, "configuredNegativeLimit");
    ok &= requireNotContainsInRange("AppController.cpp",
                                    source,
                                    begin,
                                    end,
                                    "getConfigItem(\"/config.ini\", \"Calibration\", \"neg_limit\")");
    return ok ? 0 : 1;
}
