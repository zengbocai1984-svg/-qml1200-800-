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
    const std::string appHeader = readFile("Common/AppController.h");
    const std::string mainSource = readFile("main.cpp");
    const std::string wifiHeader = readFile("Common/WifiManager.h");
    const std::string wifiSource = readFile("Common/WifiManager.cpp");

    bool ok = true;
    ok &= requireContains("AppController.h", appHeader, "void simulationStarted();");
    ok &= requireContains("main.cpp", mainSource, "wifiManager.setStatusRefreshPaused(true);");
    ok &= requireContains("main.cpp", mainSource, "wifiManager.setStatusRefreshPaused(false);");
    ok &= requireContains("WifiManager.h", wifiHeader, "Q_INVOKABLE void setStatusRefreshPaused(bool paused);");
    ok &= requireContains("WifiManager.h", wifiHeader, "bool    m_statusRefreshPaused = false;");
    ok &= requireContains("WifiManager.cpp", wifiSource, "if (m_statusRefreshPaused) {");
    ok &= requireContains("WifiManager.cpp", wifiSource, "qDebug() << \"WifiManager status refresh paused\";");
    ok &= requireContains("WifiManager.cpp", wifiSource, "qDebug() << \"WifiManager status refresh resumed\";");
    return ok ? 0 : 1;
}
