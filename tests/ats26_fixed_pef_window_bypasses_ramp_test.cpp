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
    ok &= requireContains("AppController.cpp", source, "readCurvePefBypassRampInFixedWindow");
    ok &= requireContains("AppController.cpp", source, "const bool defaultValue = !(type == 26 && param == 11);");
    ok &= requireContains("AppController.cpp", source, "const bool skipRiseLimit = fixedPefWindowActive && m_curvePefBypassRampInFixedWindow;");
    ok &= requireContains("AppController.cpp", source, "if (m_curvePefRampMs > 0 && conditionedFlow > previousPositiveFlow && !skipRiseLimit)");
    return ok ? 0 : 1;
}
