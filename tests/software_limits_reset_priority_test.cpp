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
    const std::string app = readFile("Common/AppController.cpp");
    const std::string motor = readFile("Common/MotorController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.cpp", app, "readPreferredPositionLimitPair");
    ok &= requireContains("AppController.cpp", app, "QStringLiteral(\"soft_pos_limit\")");
    ok &= requireContains("AppController.cpp", app, "QStringLiteral(\"soft_neg_limit\")");
    ok &= requireContains("AppController.cpp", app, "isConfiguredPositionUsable(curveReset");
    ok &= requireContains("AppController.cpp", app, "isConfiguredPositionUsable(resetPos");
    ok &= requireContains("AppController.cpp", app, "未配置有效曲线复位位置");
    ok &= requireContains("MotorController.cpp", motor, "readMotorLimitPair (QStringLiteral (\"soft_pos_limit\")");
    ok &= requireContains("MotorController.cpp", motor, "isMotorInt32Position (resetPosition)");
    ok &= requireContains("MotorController.cpp", motor, "intResetPosition >= minPosition");

    return ok ? 0 : 1;
}
