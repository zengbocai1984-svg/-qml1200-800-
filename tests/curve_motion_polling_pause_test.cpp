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
    const std::string appSource = readFile("Common/AppController.cpp");
    const std::string motorHeader = readFile("Common/MotorController.h");
    const std::string motorSource = readFile("Common/MotorController.cpp");

    bool ok = true;
    ok &= requireContains("MotorController.h", motorHeader, "void     pauseMotionCompletionPolling ();");
    ok &= requireContains("MotorController.h", motorHeader, "void     resumeMotionCompletionPolling ();");
    ok &= requireContains("MotorController.h", motorHeader, "void     markMotionStopped ();");
    ok &= requireContains("MotorController.cpp", motorSource, "void MotorController::pauseMotionCompletionPolling ()");
    ok &= requireContains("MotorController.cpp", motorSource, "void MotorController::resumeMotionCompletionPolling ()");
    ok &= requireContains("MotorController.cpp", motorSource, "void MotorController::markMotionStopped ()");
    ok &= requireContains("AppController.cpp", appSource, "m_motorController->pauseMotionCompletionPolling();");
    ok &= requireContains("AppController.cpp", appSource, "m_motorController->markMotionStopped();");
    ok &= requireContains("AppController.cpp", appSource, "m_motorController->resumeMotionCompletionPolling();");
    return ok ? 0 : 1;
}
