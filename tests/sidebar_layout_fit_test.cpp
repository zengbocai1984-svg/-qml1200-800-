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

int main()
{
    const std::string mainQml = readFile("qml/main.qml");
    const std::string navButton = readFile("qml/components/NavigationButton.qml");

    bool ok = true;
    ok &= requireContains("main.qml", mainQml, "text: \"SETTINGS\"");
    ok &= requireContains("main.qml", mainQml, "Layout.preferredHeight: 80");
    ok &= requireContains("main.qml", mainQml, "Item { Layout.preferredHeight: 8 }");
    ok &= requireContains("NavigationButton.qml", navButton, "Layout.preferredHeight: 80");
    ok &= requireContains("NavigationButton.qml", navButton, "width: 42");
    ok &= requireContains("NavigationButton.qml", navButton, "height: 42");
    ok &= requireNotContains("NavigationButton.qml", navButton, "Layout.preferredHeight: 98");
    return ok ? 0 : 1;
}
