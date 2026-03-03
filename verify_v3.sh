#!/bin/bash
echo "=== OS VERSION ==="
cat /etc/os-release | grep VERSION
echo "=== QMAKE CHECK ==="
QMAKE=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
$QMAKE --version 2>&1
echo "exit code: $?"