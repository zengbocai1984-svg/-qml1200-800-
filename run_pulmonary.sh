#!/bin/sh
# Pulmonary Launcher Script for A133 Board
# This script sets up the Qt environment and launches the application

export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins

exec /root/Pulmonary/bin/Pulmonary -platform linuxfb "$@"
