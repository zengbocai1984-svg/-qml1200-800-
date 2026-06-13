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

static bool requireContains(const std::string &name,
                            const std::string &content,
                            const std::string &needle)
{
    if (content.find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " missing: " << needle << std::endl;
    return false;
}

static bool requireNotContains(const std::string &name,
                               const std::string &content,
                               const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string keypad = readFile("qml/components/NumericKeypadPopup.qml");
    const std::string qrc = readFile("qml.qrc");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("NumericKeypadPopup.qml", keypad, "id: keypad");
    ok &= requireContains("NumericKeypadPopup.qml", keypad, "property bool allowSign: true");
    ok &= requireContains("NumericKeypadPopup.qml", keypad, "modelData === \"Back\" ? \"删除\"");
    ok &= requireContains("NumericKeypadPopup.qml", keypad, "text: \"取消\"");
    ok &= requireContains("NumericKeypadPopup.qml", keypad, "text: \"确认\"");
    ok &= requireContains("qml.qrc", qrc, "qml/components/NumericKeypadPopup.qml");

    ok &= requireContains("ATS24DetailPage.qml", ats24, "NumericKeypadPopup");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "NumericKeypadPopup");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "NumericKeypadPopup");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "function commitCorrectionFactor(value)");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "function commitCorrectionFactor(value)");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "function commitCorrectionFactor(value)");
    ok &= requireNotContains("ATS24DetailPage.qml", ats24, "FullKeyboard {\n        id: calibrationKeyboard");
    ok &= requireNotContains("ATS26DetailPage.qml", ats26, "FullKeyboard {\n        id: calibrationKeyboard");
    ok &= requireNotContains("C1C13DetailPage.qml", c1c13, "FullKeyboard {\n        id: calibrationKeyboard");

    return ok ? 0 : 1;
}
