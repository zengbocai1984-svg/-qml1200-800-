---
name: UpdateBootLogo
description: Updates the boot splash logo on A133/Szbaijie board by converting an image to 32-bit BMP and using the on-board szbaijie_logo_update tool via ADB.
---

# 修改开机画面技能 (Update Boot Logo Skill)

本技能用于更新 Szbaijie A133 板卡的底层开机 Logo。它解决了 A133 固件对开机图片格式要求极严的问题（必须是 **32位 RGBA BMP**，且建议分辨率为 **1280x800**）。

## 核心要求

1.  **本地 Python 环境**: 必须安装有 `Pillow` 库 (`py -m pip install Pillow`)。
2.  **ADB 连接**: 板子必须通过 USB 或网络连接到 ADB (`adb devices` 可见)。
3.  **板载工具**: 板子必须包含 `/usr/bin/szbaijie_logo_update`。

## 使用方法

### 方式一：使用自动化脚本 (推荐)

在 Windows 终端中运行以下命令：

```batch
.agent\skills\修改开机画面\scripts\update_boot_logo.bat <图片路径> [板子IP]
```

**示例**:
```batch
.agent\skills\修改开机画面\scripts\update_boot_logo.bat Resources\splash.png 192.168.5.63
```

### 方式二：手动步骤

1.  **转换图片**: 将您的 PNG 转换为 1280x800 的 32位 BMP。
    ```batch
    py .agent\skills\修改开机画面\scripts\convert_to_32bit.py input.png output.bmp
    ```
2.  **上传至板子**:
    ```batch
    adb push output.bmp /tmp/bootlogo.bmp
    ```
3.  **刷新 Logo**:
    ```batch
    adb shell "/usr/bin/szbaijie_logo_update /tmp/bootlogo.bmp"
    ```

## 技术细节

-   **分辨率**: A133 物理层分辨率通常为 `1280x800`。如果图片比例不对，可能会导致黑边或拉伸。
-   **格式**: 必须是 **32-bit RGBA BMP**。普通的 24 位 BMP 会导致无法显示或图像花屏。
-   **QML 启动页**: 
    -   本技能修改的是引导层（按下电源键瞬间显示的画面）。
    -   应用层的启动页（程序启动时的 Splash）在 `main.qml` 中通过 `file:///root/Pulmonary/bin/splash.png` 加载，可直接替换该文件实现免编译更新。

## 故障排除

-   **写入后黑屏**: 检查 BMP 是否为 32 位。可以使用 `py` 脚本验证：`py -c "from PIL import Image; print(Image.open('your.bmp').mode)"`，输出必须是 `RGBA`。
-   **工具报错**: 确保 `/tmp` 目录有写权限，且 BMP 文件路径正确。
