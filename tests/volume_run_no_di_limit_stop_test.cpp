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
    const std::string startMarker = "auto driveToPosition = [&](int32_t fromPosition";
    const std::string endMarker = "if (!m_volumeCalibrationRunning) {";
    const std::string::size_type start = source.find(startMarker);
    const std::string::size_type end = source.find(endMarker, start);

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, startMarker);
    ok &= requireContains("AppController.cpp", source, "VolumePositionReadSummary stage=%1 result=%2");
    if (start == std::string::npos || end == std::string::npos || end <= start) {
        std::cerr << "Unable to isolate volume driveToPosition block" << std::endl;
        return 1;
    }

    const std::string block = source.substr(start, end - start);
    ok &= requireContains("volume driveToPosition", block, "nearConfiguredLimit");
    ok &= requireContains("volume driveToPosition", block, "位置读数长时间无有效变化");
    ok &= requireNotContains("volume driveToPosition", block, "isPositiveLimitActive()");
    ok &= requireNotContains("volume driveToPosition", block, "isNegativeLimitActive()");
    ok &= requireNotContains("volume driveToPosition", block, "blocking hardware limit active");

    return ok ? 0 : 1;
}
