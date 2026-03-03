#!/bin/bash
set -e
echo "=== ENV CHECK ==="
echo "QMAKE_ARM=$QMAKE_ARM"
echo "=== QMAKE FILE ==="
ls -la "$QMAKE_ARM" 2>&1
echo "=== QMAKE VERSION ==="
"$QMAKE_ARM" --version 2>&1
echo "=== ldd qmake ==="
ldd "$QMAKE_ARM" 2>&1 | head -20
echo "=== DONE ==="