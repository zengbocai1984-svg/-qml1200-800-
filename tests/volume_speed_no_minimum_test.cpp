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
    bool ok = true;

    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "auto driveToPosition = ",
                                 "const int coarseSpeed = qMin(boundedSpeedRpm, 6000);");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "auto driveToPosition = ",
                                 "void AppController::requestCalibration",
                                 "const int stageSpeed = qMin(maxSpeedRpm, 6000);");
    ok &= requireNotContainsInRange("AppController.cpp",
                                    source,
                                    "void AppController::runCalibrationVolumeAfterActuatorReady",
                                    "void AppController::requestCalibration",
                                    "qBound(20,");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "int AppController::getVolumePositionSpeedRpm() const",
                                 "void AppController::saveVolumePositionSpeedRpm",
                                 "return qMin((ok && speed > 0) ? speed : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::saveVolumePositionSpeedRpm",
                                 "double AppController::getVolumeTravelCorrectionFactor",
                                 "const int boundedSpeed = qMin(speedRpm > 0 ? speedRpm : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "bool AppController::moveMotorToAbsolutePosition",
                                 "bool AppController::ensureCurveResetPositionBeforeStart",
                                 "const int coarseSpeed = qMin(speedRpm > 0 ? speedRpm : DEFAULT_VOLUME_POSITION_SPEED_RPM, 6000);");

    return ok ? 0 : 1;
}
