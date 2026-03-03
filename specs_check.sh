#!/bin/bash
QMAKE=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
QT_DIR=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new

echo "=== Available mkspecs ===" > /src/specs_check.txt
ls $QT_DIR/mkspecs/ >> /src/specs_check.txt 2>&1
echo "" >> /src/specs_check.txt
echo "=== linux-aarch64* specs ===" >> /src/specs_check.txt
ls $QT_DIR/mkspecs/ | grep -i aarch64 >> /src/specs_check.txt 2>&1
echo "" >> /src/specs_check.txt
echo "=== qmake no spec test ===" >> /src/specs_check.txt
mkdir -p /src/build-arm
cd /src/build-arm
$QMAKE /src/Pulmonary.pro CONFIG+=release CONFIG-=debug >> /src/specs_check.txt 2>&1
echo "qmake exit=$?" >> /src/specs_check.txt
ls . >> /src/specs_check.txt