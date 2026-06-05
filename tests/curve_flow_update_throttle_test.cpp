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
    ok &= requireContains("AppController.h", header, "qint64  m_lastCurveFlowUpdateMs;");
    ok &= requireContains("AppController.h", header, "void emitCurveFlowUpdateIfDue(qint64 nowMs, bool force);");
    ok &= requireContains("AppController.cpp", source, "m_lastCurveFlowUpdateMs(0)");
    ok &= requireContains("AppController.cpp", source, "m_lastCurveFlowUpdateMs = 0;");
    ok &= requireContains("AppController.cpp", source, "void AppController::emitCurveFlowUpdateIfDue(qint64 nowMs, bool force)");
    ok &= requireContains("AppController.cpp", source, "m_lastCurveFlowUpdateMs = nowMs;");
    ok &= requireContains("AppController.cpp", source, "emitCurveFlowUpdateIfDue(now, true);");
    ok &= requireContains("AppController.cpp", source, "emitCurveFlowUpdateIfDue(now, false);");
    return ok ? 0 : 1;
}
