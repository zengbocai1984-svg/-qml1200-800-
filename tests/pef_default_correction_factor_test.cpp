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
    if (source.find("DEFAULT_PEF_CORRECTION_FACTOR = 0.6") == std::string::npos) {
        std::cerr << "default PEF correction factor should be 0.6" << std::endl;
        return 1;
    }

    return 0;
}
