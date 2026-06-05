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

int main()
{
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "void logCurvePeakActualSpeedDiagnostic(double displayTargetFlow, uint16_t oneSpeedValue, int32_t motorSpeedMilliRpm);");
    ok &= requireContains("AppController.h", header, "void logCurvePeakActualSpeedSummary(const QString &reason);");
    ok &= requireContains("AppController.cpp", source, "curve_peak_speed_diag_interval_ms");
    ok &= requireContains("AppController.cpp", source, "curve_peak_speed_diag_timeout_ms");
    ok &= requireContains("AppController.cpp", source, "curve_peak_speed_diag_enabled");
    ok &= requireContains("AppController.h", header, "bool isCurvePeakActualSpeedDiagEnabled() const;");
    ok &= requireContains("AppController.cpp", source, "if (!isCurvePeakActualSpeedDiagEnabled())");
    ok &= requireContains("AppController.cpp", source, "getCurrentHighPrecisionSpeedRpmFast");
    ok &= requireContains("AppController.cpp", source, "CurvePeakActualSpeedDiag");
    ok &= requireContains("AppController.cpp", source, "CurvePeakActualSpeedSummary");
    ok &= requireContains("AppController.cpp", source, "actualFlow");
    ok &= requireContains("AppController.cpp", source, "errorRpm");
    ok &= requireContains("AppController.cpp", source, "readMs");
    ok &= requireContains("AppController.cpp", source, "m_curvePeakActualSpeedSamples");
    ok &= requireContains("AppController.cpp", source, "m_curvePeakActualSpeedFailures");
    ok &= requireContains("AppController.cpp", source, "logCurvePeakActualSpeedSummary(\"finished\")");
    ok &= requireContains("AppController.cpp", source, "logCurvePeakActualSpeedSummary(\"stopped\")");
    return ok ? 0 : 1;
}
