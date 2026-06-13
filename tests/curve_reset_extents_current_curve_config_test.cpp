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
    std::cerr << name << " should not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "const double pefCorrectionFactor = readPefCorrectionFactor(type, param);");
    ok &= requireContains("AppController.cpp", source, "const double volumeTravelLinearSlope = readVolumeTravelLinearSlope();");
    ok &= requireContains("AppController.cpp", source, "const double resetSafetyPefFactor = qMax(1.0, pefCorrectionFactor);");
    ok &= requireContains("AppController.cpp", source, "const double pefCorrectedFlow = flow * resetSafetyPefFactor;");
    ok &= requireNotContains("AppController.cpp", source, "flow > 0.0) ? flow * pefCorrectionFactor : flow");
    ok &= requireContains("AppController.cpp", source, "applyVolumeFlowLinearCompensation(pefCorrectedFlow, volumeTravelLinearSlope)");
    ok &= requireNotContains("AppController.cpp", source, "cumulativeLiters += -applyCurveSpeedTravelCorrection(applyPefCorrection(flow)) * dt;");
    return ok ? 0 : 1;
}
