#!/bin/bash
QMAKE=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
mkdir -p /src/build-arm
cd /src/build-arm
rm -rf *

$QMAKE /src/Pulmonary.pro -spec linux-aarch64-gnu-g++ CONFIG+=release CONFIG-=debug

echo "=== Makefile TARGET/DESTDIR ===" > /src/makefile_check.txt
grep -E "^(DESTDIR|TARGET|OBJECTS_DIR|MOC_DIR|RCC_DIR|QMAKE_TARGET)" Makefile >> /src/makefile_check.txt 2>&1
echo "" >> /src/makefile_check.txt
echo "=== Makefile first 30 config lines ===" >> /src/makefile_check.txt
head -50 Makefile >> /src/makefile_check.txt