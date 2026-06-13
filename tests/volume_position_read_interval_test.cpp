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
    const std::string source = readFile("Common/AppController.cpp");
    const std::string config = readFile("config.ini");

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "DEFAULT_VOLUME_POSITION_READ_INTERVAL_MS = 10");
    ok &= requireContains("AppController.cpp", source, "volume_position_read_interval_ms");
    ok &= requireContains("AppController.cpp", source, "volumePositionReadIntervalMs");
    ok &= requireContains("AppController.cpp", source, "VolumePositionReadSummary");
    ok &= requireContains("AppController.cpp", source, "readIntervalMs=%6");
    ok &= requireContains("AppController.cpp", source, "QThread::msleep(static_cast<unsigned long>(volumePositionReadIntervalMs));");
    ok &= requireContains("config.ini", config, "volume_position_read_interval_ms=10");
    return ok ? 0 : 1;
}
