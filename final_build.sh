#!/bin/bash
QMAKE=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
BUILD_DIR=/src/build-arm
LOG=/src/final_compile.log

echo "=== CLEANING build-arm ===" | tee $LOG
rm -rf "$BUILD_DIR"/*
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "=== RUNNING qmake ===" | tee -a $LOG
$QMAKE /src/Pulmonary.pro -spec linux-aarch64-gnu-g++ CONFIG+=release CONFIG-=debug 2>&1 | tee -a $LOG
QMAKE_EXIT=${PIPESTATUS[0]}
echo "qmake exit=$QMAKE_EXIT" | tee -a $LOG

if [ $QMAKE_EXIT -ne 0 ]; then
    echo "=== QMAKE FAILED ===" | tee -a $LOG
    exit 1
fi

echo "=== RUNNING make ===" | tee -a $LOG
make -j$(nproc) 2>&1 | tee -a $LOG
MAKE_EXIT=${PIPESTATUS[0]}
echo "make exit=$MAKE_EXIT" | tee -a $LOG

if [ $MAKE_EXIT -eq 0 ]; then
    echo "=== COMPILATION SUCCESSFUL ===" | tee -a $LOG
    ls -l "$BUILD_DIR/Pulmonary" | tee -a $LOG
    file "$BUILD_DIR/Pulmonary" | tee -a $LOG
else
    echo "=== COMPILATION FAILED ===" | tee -a $LOG
    exit 2
fi