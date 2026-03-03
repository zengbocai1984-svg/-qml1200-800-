#!/bin/bash
QMAKE=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
cd /tmp
mkdir -p testbuild
cd testbuild
echo "=START=" > /src/qmake_test.txt
$QMAKE --version 2>&1 | tee -a /src/qmake_test.txt
echo "exit=$?" >> /src/qmake_test.txt
echo "=END=" >> /src/qmake_test.txt