---
name: Qt VSCode 编译与调试环境配置
description: 标准化 Qt (MinGW) 项目在 VSCode 中的 CMake 构建、工具链配置及调试启动规范。
---

# Qt VSCode 编译与调试环境配置指南

本 Skill 提供了将基于 `qmake` 的项目移植到 VSCode + CMake 环境的标准化配置流程，特别是针对 Windows 下 MinGW 32位环境的适配。

## 1. CMakeLists.txt 核心配置模板

为确保 VSCode 能够正确识别 Qt 库并自动处理 MOC/RCC，请遵循以下结构：

```cmake
cmake_minimum_required(VERSION 3.5)
project(项目名 VERSION 1.0 LANGUAGES CXX)

# 1. 自动处理 Qt 元对象编译器
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 2. 强制指定 Qt5 路径避免与 Qt6 冲突
# 注意：在 VSCode 设置中通过 CMAKE_PREFIX_PATH 传递实际路径
find_package(Qt5 REQUIRED COMPONENTS Core Gui Charts SerialPort Sql Network Widgets Qml Quick)

# 3. 递归自动搜索源码 (避免手动列出数百个文件)
file(GLOB_RECURSE PROJECT_SOURCES
    "main.cpp"
    "Common/*.cpp"
    "Common/*.h"
    "MainWindow/*.cpp"
    "MainWindow/*.h"
    "MainWindow/*.ui"
    "Module_*/*.cpp"
    "Module_*/*.h"
    "Module_*/*.ui"
    "qml.qrc"
)

# 4. Windows 资源文件 (图标)
if(WIN32)
    list(APPEND PROJECT_SOURCES 项目名_resource.rc)
endif()

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

# 5. 链接 Qt 模块
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core Qt5::Gui Qt5::Charts Qt5::SerialPort 
    Qt5::Sql Qt5::Network Qt5::Widgets Qt5::Qml Qt5::Quick
)
```

## 2. VSCode 设置 (.vscode/settings.json)

必须明确指定 CMake 的路径和编译器路径，防止 VSCode 自动选择错误的（如 64 位或更高版本）编译器：

```json
{
    "cmake.cmakePath": "C:\\Qt\\Tools\\CMake_64\\bin\\cmake.exe",
    "cmake.generator": "MinGW Makefiles",
    "cmake.configureSettings": {
        "CMAKE_PREFIX_PATH": "C:/Qt/5.15.2/mingw81_32",
        "CMAKE_C_COMPILER": "C:/Qt/Tools/mingw810_32/bin/gcc.exe",
        "CMAKE_CXX_COMPILER": "C:/Qt/Tools/mingw810_32/bin/g++.exe",
        "CMAKE_MAKE_PROGRAM": "C:/Qt/Tools/mingw810_32/bin/mingw32-make.exe"
    }
}
```

## 3. 任务配置 (.vscode/tasks.json)

为了实现一键编译（支持本地 Windows 和 ARM Docker），建议配置如下任务：

```json
{
    "version": "2.0.0",
    "tasks": [
        {
            "label": "Windows: Configure",
            "type": "shell",
            "command": "C:\\Qt\\Tools\\CMake_64\\bin\\cmake.exe",
            "args": [
                "-S", "${workspaceFolder}", "-B", "${workspaceFolder}/build",
                "-G", "MinGW Makefiles",
                "-DCMAKE_BUILD_TYPE=Debug",
                "-DCMAKE_PREFIX_PATH=C:/Qt/5.15.2/mingw81_32",
                "-DCMAKE_C_COMPILER=C:/Qt/Tools/mingw810_32/bin/gcc.exe",
                "-DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw810_32/bin/g++.exe",
                " -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/mingw810_32/bin/mingw32-make.exe"
            ],
            "options": {
                "env": { "PATH": "C:\\Qt\\Tools\\mingw810_32\\bin;${env:PATH}" }
            }
        },
        {
            "label": "Windows: Build (Local MinGW)",
            "type": "shell",
            "command": "C:\\Qt\\Tools\\CMake_64\\bin\\cmake.exe",
            "args": [ "--build", "${workspaceFolder}/build", "-j", "10" ],
            "options": {
                "env": { "PATH": "C:\\Qt\\Tools\\mingw810_32\\bin;C:\\Qt\\5.15.2\\mingw81_32\\bin;${env:PATH}" }
            },
            "group": { "kind": "build", "isDefault": true },
            "dependsOn": [ "Windows: Configure" ]
        },
        {
            "label": "ARM: Build (Docker A133)",
            "type": "shell",
            "command": "powershell",
            "args": [ "-ExecutionPolicy", "Bypass", "-File", "${workspaceFolder}/build-arm.ps1" ],
            "group": { "kind": "build", "isDefault": false }
        }
    ]
}
```

## 4. 调试配置 (.vscode/launch.json)

确保 `F5` 调试时能够找到 Qt 运行所需的 DLL：

```json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "Qt Debug (Launch)",
            "type": "cppdbg",
            "request": "launch",
            "program": "${workspaceFolder}/build/Pulmonary.exe",
            "cwd": "${workspaceFolder}/build",
            "environment": [
                {
                    "name": "PATH",
                    "value": "C:\\Qt\\5.15.2\\mingw81_32\\bin;C:\\Qt\\Tools\\mingw810_32\\bin;${env:PATH}"
                }
            ],
            "MIMode": "gdb",
            "miDebuggerPath": "C:\\Qt\\Tools\\mingw810_32\\bin\\gdb.exe",
            "setupCommands": [
                {
                    "text": "-enable-pretty-printing",
                    "ignoreFailures": true
                }
            ]
        }
    ]
}
```

## 4. 常见问题排查 (Gotchas)

- **路径空格**: 尽量避免项目路径包含空格或非 ASCII 字符。
- **图标路径**: `.rc` 文件中的图标路径必须使用相对路径 `Resources\\logo.ico` 或正确的当前绝对路径。
- **构建清理**: 切换编译器环境后，务必彻底删除 `build` 文件夹重新 Configure。
- **编码**: 始终保持 `main.cpp` 中设置 `QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"))` 以避免中文乱码。
