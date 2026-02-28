#!/bin/bash

# 配置
LOCAL_BIN="Pulmonary"
LOCAL_JSON="ats26_hardcoded_curves.json"
LOCAL_SCRIPT="run_pulmonary.sh"

REMOTE_DIR="/root/Pulmonary/bin"

echo "=========================================="
echo "      A133 平板程序更新脚本"
echo "=========================================="

# 1. 检查本地文件
if [ ! -f "$LOCAL_BIN" ]; then
    echo "错误: 找不到可执行文件 $LOCAL_BIN"
    exit 1
fi

if [ ! -f "$LOCAL_JSON" ]; then
    echo "错误: 找不到配置文件 $LOCAL_JSON"
    exit 1
fi

# 2. 检查 ADB 连接
echo "正在检查设备连接..."
DEVICE_COUNT=$(adb devices | grep -v "List" | grep "device" | wc -l)

if [ "$DEVICE_COUNT" -eq "0" ]; then
    echo "❌ 未检测到 ADB 设备！"
    echo "请检查："
    echo "  1. USB 线是否连接"
    echo "  2. 板子是否开启开发者模式/ADB调试"
    echo "  3. 如果是网络连接，请先执行: adb connect <板子IP>"
    exit 1
fi

echo "✅ 检测到设备，开始部署..."

# 3. 创建远程目录（如果不存在）
adb shell "mkdir -p $REMOTE_DIR"

# 4. 推送文件
echo "--> 推送主程序 (Pulmonary)..."
adb push "$LOCAL_BIN" "$REMOTE_DIR/"

echo "--> 推送配置文件 (ats26_hardcoded_curves.json)..."
adb push "$LOCAL_JSON" "$REMOTE_DIR/"

echo "--> 推送启动脚本 (run_pulmonary.sh)..."
adb push "$LOCAL_SCRIPT" "$REMOTE_DIR/"

# 5. 设置权限
echo "--> 设置执行权限..."
adb shell "chmod +x $REMOTE_DIR/$LOCAL_BIN"
adb shell "chmod +x $REMOTE_DIR/$LOCAL_SCRIPT"

echo "=========================================="
echo "✅ 更新完成！"
echo "您可以在板子上运行以下命令启动："
echo "  cd $REMOTE_DIR"
echo "  ./run_pulmonary.sh"
echo "=========================================="
