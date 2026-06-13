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
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "CURVE_RESET_INHALE_OFFSET_FALLBACK_MAX_MM = 120.0");
    ok &= requireContains("AppController.cpp", source, "double curveResetInhaleOffsetMaxMm(const QString &configPath)");
    ok &= requireContains("AppController.cpp", source, "readPreferredPositionLimitPair(positiveLimit, negativeLimit)");
    ok &= requireContains("AppController.cpp", source, "readEffectiveEncoderUnitsPerMm(configPath) * readVolumeTravelCorrectionFactorFromConfig(configPath)");
    ok &= requireContains("AppController.cpp", source, "std::abs(positiveLimit - negativeLimit) / unitsPerMm");
    ok &= requireContains("AppController.cpp", source, "curveResetInhaleOffsetMaxMm(configPath)");
    ok &= requireNotContains("AppController.cpp", source, "MAX_CURVE_RESET_INHALE_OFFSET_MM = 120.0");

    return ok ? 0 : 1;
}
