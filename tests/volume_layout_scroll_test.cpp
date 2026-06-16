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

static bool requireNotContains(const std::string &name, const std::string &content, const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

static bool checkFile(const char *path)
{
    const std::string qml = readFile(path);
    bool ok = true;
    ok &= requireContains(path, qml, "id: volumeParameterRow");
    ok &= requireContains(path, qml, "Layout.preferredHeight: 52");
    ok &= requireContains(path, qml, "Layout.minimumHeight: 52");
    ok &= requireContains(path, qml, "Layout.topMargin: 4");
    ok &= requireContains(path, qml, "Layout.bottomMargin: 2");
    ok &= requireContains(path, qml, "Layout.preferredHeight: 42");
    ok &= requireContains(path, qml, "Layout.minimumHeight: 42");
    ok &= requireContains(path, qml, "ScrollView {");
    ok &= requireContains(path, qml, "Layout.fillHeight: true");
    ok &= requireContains(path, qml, "Layout.minimumHeight: 280");
    ok &= requireContains(path, qml, "clip: true");
    ok &= requireContains(path, qml, "ScrollBar.vertical.policy: ScrollBar.AlwaysOn");
    ok &= requireContains(path, qml, "ScrollBar.vertical.interactive: true");
    ok &= requireContains(path, qml, "anchors.fill: parent");
    ok &= requireContains(path, qml, "anchors.margins: 18");
    ok &= requireNotContains(path, qml, "anchors.centerIn: parent\n                        spacing: 30");
    return ok;
}

int main()
{
    bool ok = true;
    ok &= checkFile("qml/pages/ATS24DetailPage.qml");
    ok &= checkFile("qml/pages/ATS26DetailPage.qml");
    ok &= checkFile("qml/pages/C1C13DetailPage.qml");
    return ok ? 0 : 1;
}
