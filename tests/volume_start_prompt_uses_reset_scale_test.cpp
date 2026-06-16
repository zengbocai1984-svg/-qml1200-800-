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

    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int volumeExhaleDirection",
                                 "const double volumeStartUnitsPerMm = encoderUnitsPerMm * readVolumeTravelCorrectionFactorFromConfig(configPath);");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int volumeExhaleDirection",
                                 "startDeadbandUnits = qMax(targetToleranceUnits, static_cast<int>(std::lround(VOLUME_START_DEADBAND_MM * volumeStartUnitsPerMm)))");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int volumeExhaleDirection",
                                 "startPromptToleranceMm * volumeStartUnitsPerMm");
    ok &= requireContainsInRange("AppController.cpp",
                                 source,
                                 "void AppController::runCalibrationVolumeAfterActuatorReady",
                                 "const int volumeExhaleDirection",
                                 "static_cast<double>(startErrorUnits) / volumeStartUnitsPerMm");
    ok &= requireContains("AppController.cpp", source, "const double effectiveEncoderUnitsPerMm = encoderUnitsPerMm * volumeTravelCorrectionFactor;");

    return ok ? 0 : 1;
}
