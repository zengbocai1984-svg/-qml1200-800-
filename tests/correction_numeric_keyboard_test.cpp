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

static bool requireCountAtLeast(const std::string &name,
                                const std::string &content,
                                const std::string &needle,
                                int minCount)
{
    int count = 0;
    std::string::size_type pos = 0;
    while ((pos = content.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    if (count >= minCount) {
        return true;
    }
    std::cerr << name << " expected at least " << minCount << " occurrences of "
              << needle << ", got " << count << std::endl;
    return false;
}

static bool requireNotContains(const std::string &name,
                               const std::string &content,
                               const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " should not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string fullKeyboard = readFile("qml/components/FullKeyboard.qml");
    const std::string numericKeypadPopup = readFile("qml/components/NumericKeypadPopup.qml");
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");
    const std::string pefCorrection = readFile("qml/components/PefCorrectionControl.qml");

    bool ok = true;
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "property bool numericOnly: false");
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "visible: root.numericOnly");
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "\"DONE\", \"HIDE\"");
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "modelData === \"Back\" ? \"删除\"");
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "modelData === \"HIDE\" ? \"收起\"");
    ok &= requireContains("FullKeyboard.qml", fullKeyboard, "text: \"大写\"");

    ok &= requireContains("NumericKeypadPopup.qml", numericKeypadPopup, "modelData === \"Back\" ? \"删除\"");
    ok &= requireContains("NumericKeypadPopup.qml", numericKeypadPopup, "modelData === \"SIGN\" ? \"正负\"");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "NumericKeypadPopup");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "NumericKeypadPopup");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "NumericKeypadPopup");

    ok &= requireContains("CalibrationPage.qml", calibrationPage, "property bool allowSign: true");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "model: keypad.allowSign");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "modelData === \"SIGN\" ? \"正负\"");
    ok &= requireCountAtLeast("CalibrationPage.qml", calibrationPage, "allowSign: false", 2);
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "keypad.allowSign = false");
    ok &= requireNotContains("PefCorrectionControl.qml", pefCorrection, "root.editValue === \"\" ? \"1.000\" : root.editValue");
    ok &= requireContains("PefCorrectionControl.qml", pefCorrection, "text: root.editValue");

    return ok ? 0 : 1;
}
