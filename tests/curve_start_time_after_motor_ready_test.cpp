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

int main()
{
    const std::string source = readFile("Common/AppController.cpp");
    const std::string marker = "qDebug() << \"Curve speed control period:\" << curveControlPeriodMs << \"ms\";";
    const std::string assignment = "m_simStartTime = QDateTime::currentMSecsSinceEpoch();";
    const std::string startTimer = "m_simTimer->start(curveControlPeriodMs);";

    const std::size_t markerPos = source.find(marker);
    const std::size_t assignmentPos = source.find(assignment, markerPos == std::string::npos ? 0 : markerPos);
    const std::size_t timerPos = source.find(startTimer, markerPos == std::string::npos ? 0 : markerPos);

    bool ok = true;
    if (markerPos == std::string::npos) {
        std::cerr << "missing curve speed control period marker" << std::endl;
        ok = false;
    }
    if (assignmentPos == std::string::npos) {
        std::cerr << "m_simStartTime must be assigned after motor setup, immediately before timer start" << std::endl;
        ok = false;
    }
    if (timerPos == std::string::npos) {
        std::cerr << "missing curve timer start" << std::endl;
        ok = false;
    }
    if (ok && !(markerPos < assignmentPos && assignmentPos < timerPos)) {
        std::cerr << "m_simStartTime assignment is not between control-period log and timer start" << std::endl;
        ok = false;
    }

    return ok ? 0 : 1;
}
