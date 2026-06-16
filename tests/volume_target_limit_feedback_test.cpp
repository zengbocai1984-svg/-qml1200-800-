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

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string mainQml = readFile("qml/main.qml");

    bool ok = true;
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int coarseSpeed",
                                 "readConfiguredInt(\"soft_pos_limit\", configuredPositiveLimit)");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int coarseSpeed",
                                 "readConfiguredInt(\"soft_neg_limit\", configuredNegativeLimit)");
    ok &= requireContains("AppController.cpp", source, "emit actuatorRunBlocked(message)");
    ok &= requireContains("AppController.cpp", source, "目标位置%1超出配置限位[%2, %3]");
    ok &= requireContains("main.qml", mainQml, "property string title: \"运行已取消\"");
    ok &= requireContains("main.qml", mainQml, "text: actuatorRunBlockedDialog.title");
    return ok ? 0 : 1;
}
