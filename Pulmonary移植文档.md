# Pulmonary 项目 A133 板移植完整文档

## 目录
1. [系统环境准备](#系统环境准备)
2. [交叉编译工具链安装](#交叉编译工具链安装)
3. [Qt 5.12.12 交叉编译](#qt-51212-交叉编译)
4. [Qt Charts 模块编译](#qt-charts-模块编译)
5. [Pulmonary 项目编译](#pulmonary-项目编译)
6. [Qt Creator 配置](#qt-creator-配置)
7. [目标板部署](#目标板部署)
8. [常见问题解决](#常见问题解决)

---

## 系统环境准备

### 开发主机环境
- **操作系统**: Ubuntu 22.04 LTS (虚拟机)
- **目标板**: A133 (ARM64 架构)
- **Qt 版本**: 5.12.12
- **交叉编译器**: Linaro GCC 5.3.1

### 安装必要的依赖包

```bash
sudo apt update
sudo apt install -y build-essential git wget python3 \
    libfontconfig1-dev libfreetype6-dev libx11-dev \
    libx11-xcb-dev libxext-dev libxfixes-dev libxi-dev \
    libxrender-dev libxcb1-dev libxcb-glx0-dev \
    libxcb-keysyms1-dev libxcb-image0-dev libxcb-shm0-dev \
    libxcb-icccm4-dev libxcb-sync-dev libxcb-xfixes0-dev \
    libxcb-shape0-dev libxcb-randr0-dev libxcb-render-util0-dev \
    libxcb-util-dev libxcb-xinerama0-dev libxcb-xkb-dev \
    libxkbcommon-dev libxkbcommon-x11-dev gdb-multiarch
```

---

## 交叉编译工具链安装

### 1. 工具链位置
```
/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/
```

### 2. 关键路径
- **编译器**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++`
- **Sysroot**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc`

---

## Qt 5.12.12 交叉编译

### 1. 下载 Qt 源码

```bash
cd /opt/qt5-cross
sudo wget https://download.qt.io/archive/qt/5.12/5.12.12/single/qt-everywhere-src-5.12.12.tar.xz
sudo tar xf qt-everywhere-src-5.12.12.tar.xz
cd qt-everywhere-src-5.12.12
```

### 2. 修复 GCC 13 兼容性问题

需要在以下文件中将 `#include <limits>` 用 `#ifdef __cplusplus` 包裹：

```bash
# 修复的文件列表
qtbase/src/corelib/global/qcompilerdetection.h
qtbase/src/corelib/global/qendian.h
qtbase/src/corelib/thread/qmutex.h
qtbase/src/corelib/tools/qtimezoneprivate_p.h
qtbase/src/corelib/tools/qbytearraymatcher.h
```

修改示例：
```cpp
#ifdef __cplusplus
#include <limits>
#endif
```

### 3. 配置 Qt

```bash
export PATH=/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin:$PATH

./configure \
    -opensource \
    -confirm-license \
    -release \
    -prefix /opt/qt5-cross/qt5.12.12-aarch64 \
    -extprefix /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64 \
    -hostprefix /opt/qt5-cross/qt5.12.12-host \
    -xplatform linux-aarch64-gnu-g++ \
    -device-option CROSS_COMPILE=/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu- \
    -sysroot /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc \
    -no-opengl \
    -no-xcb \
    -no-gtk \
    -qt-freetype \
    -qt-pcre \
    -nomake examples \
    -nomake tests \
    -skip qtwebengine \
    -skip qtwayland \
    -skip qt3d
```

### 4. 编译和安装

```bash
make -j$(nproc)
sudo make install
```

### 5. 修复 qmake.conf 使用绝对路径

编辑 `/opt/qt5-cross/qt-everywhere-src-5.12.12/qtbase/mkspecs/linux-aarch64-gnu-g++/qmake.conf`：

```conf
QMAKE_CC = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc
QMAKE_CXX = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++
QMAKE_LINK = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++
QMAKE_LINK_SHLIB = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++
QMAKE_AR = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-ar cqs
QMAKE_OBJCOPY = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-objcopy
QMAKE_NM = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-nm -P
QMAKE_STRIP = /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-strip
```

同步到安装目录：
```bash
sudo cp /opt/qt5-cross/qt-everywhere-src-5.12.12/qtbase/mkspecs/linux-aarch64-gnu-g++/qmake.conf \
    /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64/mkspecs/linux-aarch64-gnu-g++/qmake.conf
```

---

## Qt Charts 模块编译

Pulmonary 项目依赖 Qt Charts 模块，需要单独编译：

```bash
export PATH=/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin:$PATH

cd /opt/qt5-cross/qt-everywhere-src-5.12.12/qtcharts

/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64/bin/qmake

make -j2
sudo make install
```

---

## Pulmonary 项目编译

### 命令行编译

```bash
cd /home/zengbocai/Desktop/Pulmonary

# 清理之前的构建
make distclean 2>/dev/null

# 使用交叉编译的 qmake
/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64/bin/qmake Pulmonary.pro

# 编译
make -j2
```

### 验证编译结果

```bash
file Pulmonary
# 输出应该是: ELF 64-bit LSB executable, ARM aarch64
```

---

## Qt Creator 配置

### 1. 添加 Qt 版本

**工具 → 选项 → Kits → Qt Versions → 添加**

- **qmake 路径**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64/bin/qmake`
- **版本名称**: `Qt 5.12.12 (A133)`

### 2. 添加编译器

**工具 → 选项 → Kits → Compilers → 添加 → GCC → C**

- **名称**: `A133 GCC`
- **编译器路径**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc`

**工具 → 选项 → Kits → Compilers → 添加 → GCC → C++**

- **名称**: `A133 G++`
- **编译器路径**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++`

### 3. 添加调试器

**工具 → 选项 → Kits → Debuggers → 添加**

- **名称**: `GDB Multiarch`
- **路径**: `/usr/bin/gdb-multiarch`

### 4. 配置设备

**工具 → 选项 → Devices → 添加 → Generic Linux Device**

- **名称**: `helperboard a133`
- **主机名**: `192.168.9.87` (根据实际 IP 修改)
- **用户名**: `root`
- **密码**: `szbaijie`

### 5. 配置 Kit

**工具 → 选项 → Kits → 添加**

- **名称**: `helperboarda133`
- **设备类型**: `Generic Linux Device`
- **设备**: `helperboard a133`
- **Sysroot**: `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc`
- **编译器 C**: `A133 GCC`
- **编译器 C++**: `A133 G++`
- **调试器**: `GDB Multiarch`
- **Qt 版本**: `Qt 5.12.12 (A133)`
- **构建设备**: `Desktop` (重要！不要选择远程设备)

### 6. 项目运行配置

在 **项目 → 运行** 页面：

#### 可执行文件
```
/root/Pulmonary/bin/run.sh
```

#### 环境变量
添加以下环境变量：
```
QT_QPA_PLATFORM_PLUGIN_PATH = /usr/helperboard/qt/plugins/platforms
QT_PLUGIN_PATH = /usr/helperboard/qt/plugins
LD_LIBRARY_PATH = /usr/helperboard/qt/lib
```

---

## 目标板部署

### 1. 部署 Qt Charts 库

```bash
scp /home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64/lib/libQt5Charts.so* root@192.168.9.87:/usr/helperboard/qt/lib/
```

### 2. 更新 ldconfig

在目标板上执行：
```bash
ssh root@192.168.9.87 "echo '/usr/helperboard/qt/lib' > /etc/ld.so.conf.d/helperboard-qt.conf && ldconfig"
```

### 3. 创建运行脚本

在目标板上创建 `/root/Pulmonary/bin/run.sh`：

```bash
#!/bin/sh
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins
export QT_QPA_FONTDIR=/usr/share/fonts
exec /root/Pulmonary/bin/Pulmonary -platform linuxfb "$@"
```

赋予执行权限：
```bash
chmod +x /root/Pulmonary/bin/run.sh
```

### 4. 验证字体

确认目标板上有字体文件：
```bash
ls /usr/share/fonts/
# 应该包含:
# - LiberationSans-Regular.ttf (英文)
# - SourceHanSansCN-Regular.ttf (中文)
```

---

## 常见问题解决

### 1. 编译时出现 `#include <limits>` 错误

**原因**: GCC 13 不允许在 C 代码中包含 C++ 头文件

**解决**: 用 `#ifdef __cplusplus` 包裹所有 `#include <limits>`

### 2. qmake 报错 "Cannot run target compiler"

**原因**: qmake.conf 使用相对路径，依赖 PATH 环境变量

**解决**: 修改 qmake.conf 使用绝对路径

### 3. 运行时提示 "libQt5Charts.so.5: cannot open shared object file"

**原因**: Qt Charts 库未部署到目标板

**解决**: 
1. 上传 libQt5Charts.so* 到目标板
2. 运行 ldconfig 更新缓存

### 4. 运行时提示 "Could not find the Qt platform plugin"

**原因**: 环境变量未正确设置

**解决**: 确保设置了 `QT_QPA_PLATFORM_PLUGIN_PATH` 和 `QT_PLUGIN_PATH`

### 5. 程序运行但文字不显示

**原因**: Qt 找不到字体文件

**解决**: 设置 `QT_QPA_FONTDIR=/usr/share/fonts`

### 6. Qt Creator 部署时提示 "创建目录失败"

**原因**: 
- 目标板未连接
- "构建设备" 设置错误

**解决**: 
1. 确认目标板网络连接
2. 在 Kit 配置中将 "构建设备" 设为 "Desktop"

### 7. 退出代码 255

**原因**: 
- 缺少 `-platform linuxfb` 参数
- 环境变量未传递

**解决**: 使用 run.sh 包装脚本

---

## 附录：关键路径汇总

### 开发主机路径

| 项目 | 路径 |
|------|------|
| Qt 源码 | `/opt/qt5-cross/qt-everywhere-src-5.12.12` |
| Qt 安装目录 | `/opt/qt5-cross/qt5.12.12-aarch64` |
| Qt extprefix | `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64` |
| 交叉编译器 | `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin` |
| Sysroot | `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc` |
| 项目源码 | `/home/zengbocai/Desktop/Pulmonary` |

### 目标板路径

| 项目 | 路径 |
|------|------|
| Qt 库 | `/usr/helperboard/qt/lib` |
| Qt 插件 | `/usr/helperboard/qt/plugins` |
| 应用程序 | `/root/Pulmonary/bin/Pulmonary` |
| 运行脚本 | `/root/Pulmonary/bin/run.sh` |
| 字体目录 | `/usr/share/fonts` |

---

## 版本信息

- **文档创建日期**: 2026-01-06
- **Qt 版本**: 5.12.12
- **GCC 版本**: Linaro 5.3.1
- **目标架构**: ARM64 (aarch64)
- **目标板**: A133

---

**文档完成！** 🎉
