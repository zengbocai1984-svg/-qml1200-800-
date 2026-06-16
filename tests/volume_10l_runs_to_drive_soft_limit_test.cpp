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

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "const bool runToDriveSoftwareLimit");
    ok &= requireContains("AppController.cpp", source, "std::abs(volumeLiters - 10.0) < 0.001");
    ok &= requireContains("AppController.cpp", source, "!runToDriveSoftwareLimit && !isWithinConfiguredLimits(targetPosition)");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "auto driveToPosition = ",
                                 "if (!m_volumeCalibrationRunning)",
                                 "bool reachedDriveSoftwareLimit = false;");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "auto driveToPosition = ",
                                 "if (!m_volumeCalibrationRunning)",
                                 "allowDriveSoftwareLimitRun && nearConfiguredLimit");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "auto driveToPosition = ",
                                 "if (!m_volumeCalibrationRunning)",
                                 "reachedDriveSoftwareLimit = true;");
    ok &= requireContains("AppController.cpp", source, "10L目标超出配置限位，按同速运行到驱动器软件限位");
    ok &= requireContains("AppController.cpp", source, "runToDriveSoftwareLimit ? QStringLiteral(\"容积校准推进到软件限位\") : QStringLiteral(\"容积校准推进\")");
    return ok ? 0 : 1;
}
