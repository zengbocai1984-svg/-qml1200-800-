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

static bool contains(const std::string &content, const std::string &needle)
{
    if (content.find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << "missing: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string qml = readFile("qml/pages/MVVPage.qml");
    bool ok = true;

    ok &= contains(qml, "id: chartPanel");
    ok &= contains(qml, "id: controlsPanel");
    ok &= contains(qml, "Layout.fillHeight: true");
    ok &= contains(qml, "Layout.preferredHeight: 96");
    ok &= contains(qml, "id: metricsRow");
    ok &= contains(qml, "id: actionsRow");
    ok &= contains(qml, "Layout.preferredHeight: 58");

    const bool oldTallStatsCards =
        qml.find("Layout.fillHeight: true\n                    radius: Theme.defaultRadius\n                    color: Theme.panelColor") != std::string::npos;
    if (oldTallStatsCards) {
        std::cerr << "MVV stats cards still use fillHeight and can stretch over the chart" << std::endl;
        ok = false;
    }

    if (qml.find("GridLayout {") != std::string::npos && qml.find("columns: 2") != std::string::npos) {
        std::cerr << "MVV manual controls still use 2x2 grid layout" << std::endl;
        ok = false;
    }

    return ok ? 0 : 1;
}
