#!/bin/sh
# Pulmonary Launcher Script for A133 Board
# This script sets up the Qt environment and launches the application

export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins

# 禁用EGL模拟器扩展检查，解决"EGL library doesn't support Emulator extensions"错误
export QT_OPENGL=software
export QT_XCB_GL_INTEGRATION=none
export LIBGL_ALWAYS_SOFTWARE=1

exec /root/Pulmonary/bin/Pulmonary -platform linuxfb "$@"
