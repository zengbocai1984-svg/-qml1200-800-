#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static std::string readFile(const char *path)
{
    std::ifstream file(path);
    if (!file) {
        std::cerr << "failed to open: " << path << std::endl;
        std::exit(2);
    }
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
    ok &= requireContains("AppController.h", header, "qint64  m_lastCurveUiUpdateMs;");
    ok &= requireContains("AppController.h", header, "int curveUiUpdateIntervalMs() const;");
    ok &= requireContains("AppController.h", header, "void emitCurveUiUpdateIfDue(qint64 nowMs, bool force);");
    ok &= requireContains("AppController.cpp", source, "const int DEFAULT_CURVE_UI_UPDATE_INTERVAL_MS = 50;");
    ok &= requireContains("AppController.cpp", source, "curve_ui_update_interval_ms");
    ok &= requireContains("AppController.cpp", source, "void AppController::emitCurveUiUpdateIfDue(qint64 nowMs, bool force)");
    ok &= requireContains("AppController.cpp", source, "emitCurveUiUpdateIfDue(now, false);");
    ok &= requireContains("AppController.cpp", source, "emitCurveUiUpdateIfDue(QDateTime::currentMSecsSinceEpoch(), true);");
    return ok ? 0 : 1;
}
