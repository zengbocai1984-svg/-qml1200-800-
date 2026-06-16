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
    std::cerr << name << " must not contain: " << needle << std::endl;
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
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");
    const std::string config = readFile("config.ini");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "volumeResetPromptRequested(QString message)");
    ok &= requireContains("AppController.cpp", source, "DEFAULT_VOLUME_START_PROMPT_TOLERANCE_MM = 2.00");
    ok &= requireContains("AppController.cpp", source, "DEFAULT_VOLUME_START_FORWARD_OFFSET_MM = 0.0");
    ok &= requireContains("Common/VolumeStartPosition.h", readFile("Common/VolumeStartPosition.h"), "SAFE_VOLUME_START_LIMIT_MARGIN_MM = 5.0");
    ok &= requireContains("AppController.cpp", source, "volume_start_prompt_tolerance_mm");
    ok &= requireContains("AppController.cpp", source, "emit volumeResetPromptRequested(message)");
    ok &= requireContains("AppController.cpp", source, "从当前位置");
    ok &= requireContains("AppController.cpp", source, "volumeExhaleDirectionFromLimits");
    ok &= requireContains("AppController.cpp", source, "呼气方向");
    ok &= requireContains("AppController.cpp", source, "static_cast<qint64>(volumeExhaleDirection) * travelUnits");
    ok &= requireNotContains("AppController.cpp", source, "static_cast<qint64>(currentPosition) + travelUnits");
    ok &= requireNotContains("AppController.cpp", source, "\"容积校准回起点\"");
    ok &= requireNotContains("AppController.cpp", source, "driveToPosition(startPosition");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "void AppController::requestCalibration",
                                 "m_motorController->stopMotorMonitoring();");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "void AppController::requestCalibration",
                                 "resumeVolumeMotorMonitoring");
    ok &= requireContains("config.ini", config, "volume_start_prompt_tolerance_mm=2.0");

    ok &= requireContains("ATS24DetailPage.qml", ats24, "volumeResetPromptDialog");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "onVolumeResetPromptRequested");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "volumeResetPromptDialog");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "onVolumeResetPromptRequested");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "volumeResetPromptDialog");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "onVolumeResetPromptRequested");
    return ok ? 0 : 1;
}
