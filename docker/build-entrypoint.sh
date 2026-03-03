#!/bin/bash
# ==============================================================================
# 容器内编译入口脚本
# 功能: 在 /src 挂载的项目中执行 qmake + make 交叉编译
# 输出: /src/build-arm/Pulmonary (ELF aarch64)
# ==============================================================================
set -e

echo "============================================"
echo "  Pulmonary A133 aarch64 Cross Compiler"
echo "============================================"
echo "CROSS_TOOLS : $CROSS_TOOLS"
echo "QMAKE_ARM   : $QMAKE_ARM"
echo ""

# 验证 qmake 是否存在
if [ ! -f "$QMAKE_ARM" ]; then
    echo "[ERROR] qmake not found: $QMAKE_ARM"
    echo "        Searching for qmake in toolchain..."
    find /opt -name "qmake" 2>/dev/null
    exit 1
fi

# 验证交叉编译器
if ! command -v aarch64-linux-gnu-gcc &> /dev/null; then
    echo "[ERROR] aarch64-linux-gnu-gcc not found in PATH"
    exit 1
fi

echo "[INFO] Compiler: $(aarch64-linux-gnu-gcc --version | head -1)"
echo "[INFO] qmake   : $($QMAKE_ARM --version | head -1)"
echo ""

# 创建输出目录
BUILD_DIR=/src/build-arm
mkdir -p "$BUILD_DIR"

# 清空重编模式
if [ "${CLEAN_BUILD:-0}" = "1" ]; then
    echo "[INFO] CLEAN_BUILD=1, cleaning $BUILD_DIR ..."
    rm -rf "${BUILD_DIR:?}"/*
fi

cd "$BUILD_DIR"

# qmake 配置
echo "[INFO] Running qmake..."
"$QMAKE_ARM" /src/Pulmonary.pro \
    -spec linux-aarch64-gnu-g++ \
    CONFIG+=release \
    CONFIG-=debug

# 编译
CORES=$(nproc 2>/dev/null || echo 4)
echo "[INFO] Running make with -j${CORES}..."
make -j"$CORES"

echo ""
echo "============================================"
echo "  Build SUCCESS!"
echo "  Output: build-arm/Pulmonary"
echo "  Type  : $(file $BUILD_DIR/Pulmonary)"
echo "============================================"
