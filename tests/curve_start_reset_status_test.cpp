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

static bool requireContainsInRange(const std::string &name,
                                   const std::string &content,
                                   const std::string &beginNeedle,
                                   const std::string &endNeedle,
                                   const std::string &needle)
{
    const std::size_t begin = content.find(beginNeedle);
    const std::size_t end = content.find(endNeedle, begin == std::string::npos ? 0 : begin);
    if (begin == std::string::npos || end == std::string::npos || end <= begin) {
        std::cerr << name << " missing range: " << beginNeedle << " -> " << endNeedle << std::endl;
        return false;
    }
    if (content.substr(begin, end - begin).find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " range missing: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");
    const std::string ats24 = readFile("qml/pages/ATS24DetailPage.qml");
    const std::string ats26 = readFile("qml/pages/ATS26DetailPage.qml");
    const std::string c1c13 = readFile("qml/pages/C1C13DetailPage.qml");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "Q_PROPERTY(bool curveStartResetInProgress READ isCurveStartResetInProgress NOTIFY curveStartResetInProgressChanged)");
    ok &= requireContains("AppController.h", header, "bool isCurveStartResetInProgress() const");
    ok &= requireContains("AppController.h", header, "void curveStartResetInProgressChanged(bool inProgress);");
    ok &= requireContains("AppController.h", header, "void setCurveStartResetInProgress(bool inProgress);");
    ok &= requireContains("AppController.cpp", source, "setCurveStartResetInProgress(true);");
    ok &= requireContains("AppController.cpp", source, "setCurveStartResetInProgress(false);");
    ok &= requireContains("AppController.cpp", source, "emit curveStartResetInProgressChanged(inProgress);");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::requestResetToPosition",
                                 "void AppController::onMotorStatusUpdated",
                                 "setCurveStartResetInProgress(true);");
    ok &= requireContainsInRange("AppController.cpp", source,
                                 "void AppController::requestResetToPosition",
                                 "void AppController::onMotorStatusUpdated",
                                 "QCoreApplication::processEvents();");

    ok &= requireContains("ATS24DetailPage.qml", ats24, "property bool curveStartResetting: appCore ? appCore.curveStartResetInProgress : false");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "property bool curveStartResetting: appCore ? appCore.curveStartResetInProgress : false");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "property bool curveStartResetting: appCore ? appCore.curveStartResetInProgress : false");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "curveStartResetting ? \"复位中\"");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "curveStartResetting ? \"复位中\"");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "curveStartResetting ? \"复位中\"");
    ok &= requireContains("ATS24DetailPage.qml", ats24, "enabled: !curveStartResetting");
    ok &= requireContains("ATS26DetailPage.qml", ats26, "enabled: !curveStartResetting");
    ok &= requireContains("C1C13DetailPage.qml", c1c13, "enabled: !curveStartResetting");
    return ok ? 0 : 1;
}
