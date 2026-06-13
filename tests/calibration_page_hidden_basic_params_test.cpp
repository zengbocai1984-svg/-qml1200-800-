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
    std::cerr << name << " should hide: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string calibrationPage = readFile("qml/pages/CalibrationPage.qml");

    bool ok = true;
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"速度转换系数\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"容积转换系数\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"控制周期\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"位置校正 Kp\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"最大补偿量\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"位置读取间隔\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF保持时间\"");
    ok &= requireNotContains("CalibrationPage.qml", calibrationPage, "label: \"ATS26-11 PEF上升时间\"");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "label: \"正向软件限位\"");
    ok &= requireContains("CalibrationPage.qml", calibrationPage, "label: \"前进限位编码\"");
    return ok ? 0 : 1;
}
