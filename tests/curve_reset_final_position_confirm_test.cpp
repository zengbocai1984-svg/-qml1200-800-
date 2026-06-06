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

    bool ok = true;
    ok &= requireContains("AppController.cpp", source, "CURVE_RESET_CONFIRM_MAX_ATTEMPTS");
    ok &= requireContains("AppController.cpp", source, "CURVE_RESET_CONFIRM_SPEED_RPM");
    ok &= requireContains("AppController.cpp", source, "曲线启动复位完成确认");
    ok &= requireContains("AppController.cpp", source, "finalError");
    ok &= requireContains("AppController.cpp", source, "二次校正");
    ok &= requireContains("AppController.cpp", source, "自动复位最终误差");
    return ok ? 0 : 1;
}
