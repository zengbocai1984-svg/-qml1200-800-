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
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");
    const std::string config = readFile("config.ini");

    const std::string expectedPoints = "property var calibrationPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]";

    bool ok = true;
    ok &= requireContains("ATS24DetailPage.qml", ats24, expectedPoints);
    ok &= requireContains("ATS26DetailPage.qml", ats26, expectedPoints);
    ok &= requireContains("C1C13DetailPage.qml", c1c13, expectedPoints);
    ok &= requireContains("config.ini", config, "volume_travel_correction_factor_9l=1.0000");
    ok &= requireContains("config.ini", config, "volume_travel_correction_factor_10l=1.0000");

    return ok ? 0 : 1;
}
