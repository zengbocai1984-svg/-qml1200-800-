#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

std::string readFile(const char *path)
{
    std::ifstream file(path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool requireContains(const char *path, const std::string &text, const char *needle)
{
    if (text.find(needle) == std::string::npos) {
        std::cerr << path << " missing: " << needle << std::endl;
        return false;
    }
    return true;
}

int main()
{
    const std::string qml = readFile("qml/pages/CalibrationPage.qml");
    const std::string header = readFile("Common/AppController.h");
    const std::string app = readFile("Common/AppController.cpp");
    const std::string motorHeader = readFile("Common/MotorController.h");
    const std::string motor = readFile("Common/MotorController.cpp");

    bool ok = true;
    ok &= requireContains("CalibrationPage.qml", qml, "driveSpeedAccelMs");
    ok &= requireContains("CalibrationPage.qml", qml, "driveSpeedDecelMs");
    ok &= requireContains("CalibrationPage.qml", qml, "label: \"速度加速时间\"");
    ok &= requireContains("CalibrationPage.qml", qml, "label: \"速度减速时间\"");
    ok &= requireContains("CalibrationPage.qml", qml, "appCore.applyDriveSpeedDynamics");
    ok &= requireContains("AppController.h", header, "Q_INVOKABLE bool applyDriveSpeedDynamics()");
    ok &= requireContains("AppController.cpp", app, "drive_speed_accel_ms");
    ok &= requireContains("AppController.cpp", app, "drive_speed_decel_ms");
    ok &= requireContains("AppController.cpp", app, "configureDriveSpeedDynamics");
    ok &= requireContains("MotorController.h", motorHeader, "configureDriveSpeedDynamics");
    ok &= requireContains("MotorController.cpp", motor, "writeRegister16Checked (0x06, 0x05");
    ok &= requireContains("MotorController.cpp", motor, "writeRegister16Checked (0x06, 0x06");
    return ok ? 0 : 1;
}
