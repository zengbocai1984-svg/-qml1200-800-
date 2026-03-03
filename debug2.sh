#!/bin/bash
OUT=/src/debug_result.txt
echo "=== ENV ===" > $OUT
echo "QMAKE_ARM=$QMAKE_ARM" >> $OUT
echo "=== ldd qmake ===" >> $OUT
ldd "$QMAKE_ARM" >> $OUT 2>&1
echo "=== qmake --version ===" >> $OUT
"$QMAKE_ARM" --version >> $OUT 2>&1
echo "=== EXIT ===" >> $OUT