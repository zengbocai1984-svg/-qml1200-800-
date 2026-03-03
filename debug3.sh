#!/bin/bash
OUT=/src/debug3.txt
echo "=== QMAKE NEW ===" > $OUT
/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake --version >> $OUT 2>&1
echo "exit: $?" >> $OUT
echo "=== QMAKE OLD ===" >> $OUT
/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-old/bin/qmake --version >> $OUT 2>&1
echo "exit: $?" >> $OUT
echo "=== WHICH GCC ===" >> $OUT
which aarch64-linux-gnu-gcc >> $OUT
aarch64-linux-gnu-gcc --version | head -1 >> $OUT
echo "=== SPEC CHECK ===" >> $OUT
ls /opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/mkspecs/linux-aarch64-gnu-g++/ >> $OUT 2>&1