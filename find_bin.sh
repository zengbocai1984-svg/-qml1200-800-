#!/bin/bash
OUT=/src/find_binary.txt
echo "=== find Pulmonary binary ===" > $OUT
find /src -name "Pulmonary" -not -path "*/Resources/*" -not -name "*.pro" 2>/dev/null >> $OUT
echo "=== build-arm contents ===" >> $OUT
ls -la /src/build-arm/ >> $OUT 2>&1
echo "=== Makefile DESTDIR ===" >> $OUT
grep -i "DESTDIR\|TARGET\|OBJECTS_DIR" /src/build-arm/Makefile 2>/dev/null | head -20 >> $OUT