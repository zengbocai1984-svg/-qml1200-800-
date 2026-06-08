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
    const std::string config = readFile("config.ini");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "struct CurvePefSpeedPoint");
    ok &= requireContains("AppController.h", header, "QVector<CurvePefSpeedPoint> m_curvePefSpeedTable;");
    ok &= requireContains("AppController.h", header, "bool lookupCurvePefSpeedOverrideMilliRpm(int32_t &motorSpeedMilliRpm) const;");
    ok &= requireContains("AppController.cpp", source, "curve_pef_speed_table_enabled_%1_%2");
    ok &= requireContains("AppController.cpp", source, "curve_pef_speed_table_%1_%2");
    ok &= requireContains("AppController.cpp", source, "lookupCurvePefSpeedOverrideMilliRpm(motorSpeedMilliRpm)");
    ok &= requireContains("config.ini", config, "curve_pef_speed_table_enabled_26_11=false");
    ok &= requireContains("config.ini", config, "curve_pef_speed_table_26_11=");
    ok &= requireContains("config.ini", config, "curve_pef_speed_table_enabled_26_12=false");
    ok &= requireContains("config.ini", config, "curve_pef_speed_table_26_12=");
    return ok ? 0 : 1;
}
