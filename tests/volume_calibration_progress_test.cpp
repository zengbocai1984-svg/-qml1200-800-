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
    const std::string header = readFile("Common/AppController.h");
    const std::string source = readFile("Common/AppController.cpp");

    bool ok = true;
    ok &= requireContains("AppController.h", header, "Q_PROPERTY(double volumeCalibrationProgress READ volumeCalibrationProgress NOTIFY volumeCalibrationProgressChanged)");
    ok &= requireContains("AppController.h", header, "double volumeCalibrationProgress() const");
    ok &= requireContains("AppController.h", header, "void volumeCalibrationProgressChanged()");
    ok &= requireContains("AppController.h", header, "double  m_volumeCalibrationProgress");
    ok &= requireContains("AppController.h", header, "void setVolumeCalibrationProgress(double progress)");
    ok &= requireContains("AppController.cpp", source, "m_volumeCalibrationProgress(0.0)");
    ok &= requireContains("AppController.cpp", source, "double AppController::volumeCalibrationProgress() const");
    ok &= requireContains("AppController.cpp", source, "void AppController::setVolumeCalibrationProgress(double progress)");
    ok &= requireContains("AppController.cpp", source, "setVolumeCalibrationProgress(0.0);");
    ok &= requireContains("AppController.cpp", source, "const double progress =");
    ok &= requireContains("AppController.cpp", source, "setVolumeCalibrationProgress(progress);");
    ok &= requireContains("AppController.cpp", source, "setVolumeCalibrationProgress(1.0);");
    return ok ? 0 : 1;
}
