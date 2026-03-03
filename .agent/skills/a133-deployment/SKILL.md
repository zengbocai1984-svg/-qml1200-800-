---
name: Pulmonary A133 板子部署技能
description: 标准化部署 Pulmonary (1200x800 QML版本) 到 HelperA333 板子的完整流程，支持 SSH (WiFi) 和串口 (USB TTL) 两种方式。
---
# Pulmonary A133 板子部署 (标准操作手册)

## 一、板子基本信息

| 项目                     | 值                              |
| ------------------------ | ------------------------------- |
| 板子型号                 | Allwinner A133 (HelperA333)     |
| 操作系统                 | Ubuntu 22.04.4 LTS (aarch64)    |
| Qt 版本                  | Qt 5.12.12 (交叉编译)           |
| 显示方式                 | linuxfb (`/dev/fb0`) 或 EGLFS |
| 屏幕分辨率               | 1200x800                        |
| **SSH/串口用户名** | `root`                        |
| **SSH/串口密码**   | `szbaijie`                    |

## 二、新板子首次设置 WiFi（必读）

**新板子没有 IP，必须先通过串口配置 WiFi，然后才能用 SSH 部署。**

### 步骤 1：用串口线连接板子

- 将 USB TTL 调试线接入电脑 USB 口，设备节点为 `/dev/ttyUSB0`
- 波特率：115200
- 芯片：CH340（`lsusb` 可看到 `QinHeng Electronics CH340`）

### 步骤 2：获取串口登录 Shell

用以下 Python 脚本连接并登录：

```python
import serial, time
ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=2)
ser.write(b'\n')
time.sleep(0.5)
buf = ser.read_all().decode('utf-8', errors='ignore')
if 'login:' in buf:
    ser.write(b'root\n')
    time.sleep(0.5)
    ser.write(b'szbaijie\n')
    time.sleep(1)
print(ser.read_all().decode('utf-8', errors='ignore'))
ser.close()
```

或者用 minicom/screen 等串口终端工具直接连接：

```bash
minicom -b 115200 -D /dev/ttyUSB0
# 或
screen /dev/ttyUSB0 115200
```

### 步骤 3：在串口 Shell 中连接 WiFi

**使用 nmcli 连接（推荐）：**

```bash
# 1. 启动 NetworkManager（如果没运行）
systemctl start NetworkManager

# 2. 搜索附近 WiFi（确认 SSID 可见）
nmcli dev wifi rescan && sleep 3 && nmcli dev wifi list

# 3. 连接 WiFi（替换为实际的 SSID 和密码）
nmcli dev wifi connect '<WiFi名称>' password '<WiFi密码>'

# 成功会显示：Device 'wlan0' or 'p2p0' successfully activated
```

**注意事项：**

- WiFi 名称和密码根据现场环境填写，**不固定**
- 如果密码含中文字符，必须在板子串口 Shell 中直接手动输入，不要通过 Python 脚本发送（Python 串口发送中文密码会失败）
- 如果连接失败提示 `Secrets were required`，通常是密码错误或中文字符编码问题

### 步骤 4：查询板子 IP

```bash
# 查看所有网卡 IP
ifconfig

# 只看 WiFi 相关网卡 IP（p2p0 或 wlan0）
nmcli -g IP4.ADDRESS dev show p2p0
nmcli -g IP4.ADDRESS dev show wlan0

# 或者
ip addr show p2p0
ip addr show wlan0
```

**典型输出：** `192.168.5.63/24` → IP 是 `192.168.5.63`

> ⚠️ **注意：WiFi IP 不固定！**
> 路由器 DHCP 每次分配的 IP 可能不同，换板子或重启后都需要重新查询 IP。
> 建议通过串口查询后再进行 SSH 部署。

### 步骤 5：验证 SSH 可达

在 Host 上测试（替换为实际 IP）：

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@<板子IP> "echo SSH连接成功"
```

### WiFi 重启后自动重连

NetworkManager 会记住已连接的 WiFi，**重启后自动重连**，无需再次配置。
但 IP 可能变化，部署前仍需通过串口查询当前 IP。

---

## 三、连接方式

### 方式 A：SSH (WiFi) — 推荐，速度快

**前提条件：** 板子已连接 WiFi（见上方「新板子首次设置 WiFi」章节）。

> ⚠️ **WiFi IP 不固定**，每台板子、每次重启后 IP 可能不同，部署前必须先查询。

**当前有效设备信息 (2026-03)：**

- **目标 IP**: `192.168.0.241` (主备选: `10.19.92.234`)
- **SSID**: `ChinaNet-PQtH6X-5G`
- **WiFi 密码**: `cxdx9472`

**部署前查询板子当前 IP（通过串口）：**

```bash
# 方法 1（推荐）：从 Host 端用 echo 发命令到串口
echo -e "\nnmcli -g IP4.ADDRESS dev show p2p0\n" > /dev/ttyUSB0 && sleep 2 && timeout 3 cat /dev/ttyUSB0

# 方法 2：串口登录后执行
nmcli -g IP4.ADDRESS dev show p2p0
# 或
ifconfig | grep 'inet ' | grep -v 127
```

**测试 SSH 连接（当前 IP: 192.168.0.241）：**

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.0.241 "echo SSH连接成功"
```

### 方式 B：串口 (USB TTL) — 无网络时使用

**硬件：** 调试串口线接电脑 USB，芯片为 CH340 (`/dev/ttyUSB0`)

**波特率：** 115200

通过 Python 脚本交互（推荐）：

```python
import serial, time

ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=2)
ser.write(b'\n')
time.sleep(0.5)

# 如需登录
buf = ser.read_all().decode('utf-8', errors='ignore')
if 'login:' in buf:
    ser.write(b'root\n')
    time.sleep(0.5)
    ser.write(b'szbaijie\n')
    time.sleep(1)
    ser.read_all()

# 发送命令
ser.write(b'命令\n')
time.sleep(1)
print(ser.read_all().decode('utf-8', errors='ignore'))
ser.close()
```

---

## 三、Docker 交叉编译 (Windows 推荐)

为了解决 Windows 下环境配置复杂、路径硬编码以及 glibc 版本不匹配的问题，推荐使用 Docker 镜像进行交叉编译。

### 1. 环境准备

- **基础镜像**: `ubuntu:24.04` (必须，因为工具链 qmake 需要 GLIBC 2.38+)
- **工具链**: `gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu`
- **Qt 版本**: `5.12.12`
- **核心文件**: 项目根目录下的 `build-arm.ps1` 和 `docker/` 目录。

### 2. 编译步骤 (Windows 一键式)

 针对版本更新（如从 v2.0.1 升级到 v2.0.3）或 QML 代码修改，**强烈建议执行全量部署脚本**。

 在项目根目录下，直接在 PowerShell 窗口运行：

```powershell
 # 🚀 推荐：一键全量编译并部署到 192.168.0.241板子
 .\deploy_to_241.ps1
```

#### 如果只需单纯编译 (增量):

```powershell
 # 执行增量编译 (使用 build-arm.ps1)
 .\build-arm.ps1
```

#### ⚠️ 重要：版本号同步与 QML 生效

 由于 Qt 会将 QML 编译进资源文件，普通的增量 `make` 有时无法检测到 QML 的细微变化。**若发现板子上的 UI 没有更新，必须执行：**

```powershell
 $env:CLEAN_BUILD=1; .\build-arm.ps1
 # 或使用一键脚本（内置了全量重编逻辑）
 .\deploy_to_241.ps1
```

#### 手动 Docker 编译命令 (万能备选):

```powershell
# 挂载本地代码到 Docker 内部，执行 Full Clean Build
docker run --rm -v "${PWD}:/src" pulmonary_kernel_builder:latest bash -c "cd /src && /opt/toolchain/aarch64/bin/qmake Pulmonary.pro CONFIG+=release && make clean && make -j4"
```

### 3. 部署前验证 (防止版本错误)

部署前，在 Windows PowerShell (需要 WSL) 或 Git Bash 中验证生成的二进制文件是否包含目标版本号：

```bash
# 检查二进制文件中是否包含版本字符串
wsl strings Pulmonary | grep "v2.0"
```

### 4. 技术核心与解决的问题 (Troubleshooting)

- **GLIBC 版本冲突**: 工具链中的 qmake 是在较新的 Linux 环境编译的，要求 GLIBC 2.38。Ubuntu 22.04 (glibc 2.35) 会报错。**解决方法**: 使用 `ubuntu:24.04` 作为 Docker 基础镜像。
- **qmake 路径硬编码**: 原工具链中的 qmake 内部硬编码了原开发者的绝对路径，导致无法找到 mkspecs（报错 `Could not find qmake spec`）。
  - **解决方法**: 在容器内 qmake 所在 bin 目录下创建 `qt.conf`，内容如下：
    ```ini
    [Paths]
    Prefix = /opt/.../qt5.12.12-aarch64-new
    Sysroot = /opt/.../aarch64-linux-gnu/libc
    Headers = include
    Libraries = lib
    Binaries = bin
    Mkspecs = mkspecs
    ```
- **找不到 features.h**: 交叉编译时编译器不知道标准库位置。
  - **解决方法**: 在 `qt.conf` 中显式指定 `Sysroot`，qmake 会自动在编译命令中注入 `--sysroot` 参数。

### 4. 验证架构

编译完成后，可通过以下命令验证：

```bash
file build-arm/Pulmonary
# 输出应包含: ELF 64-bit LSB executable, ARM aarch64
```

---

## 四、SSH 部署 (WiFi) — 推荐

适用于板子已联网的情况（如本次目标板 `192.168.0.241`），速度快。

### 1. 部署脚本结构

在 Windows 下使用 Docker 触发部署（无需在 Windows 安装 `sshpass`）：

```bash
BOARD="root@192.168.0.241"
PASS="szbaijie"
# 部署路径
BOARD_DIR="/root/Pulmonary/bin"
# 启动脚本
LAUNCH_SCRIPT="/root/run_pulmonary.sh"
```

### 2. 精简版自动化部署 (Docker 触发)

 若不使用 `deploy_to_241.ps1` 脚本，可手动执行：

```powershell
 # 容器镜像统一使用: pulmonary_kernel_builder:latest
 $target_ip = "192.168.0.241"
 $cmd = "apt-get update > /dev/null 2>&1 && apt-get install -y sshpass > /dev/null 2>&1 && " +
        "sshpass -p 'szbaijie' scp -o StrictHostKeyChecking=no /src/Pulmonary /src/ats26_hardcoded_curves.json root@${target_ip}:/root/Pulmonary/bin/ && " +
        "sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@${target_ip} 'chmod +x /root/Pulmonary/bin/Pulmonary && killall Pulmonary 2>/dev/null; nohup /root/run_pulmonary.sh > /tmp/pulmonary.log 2>&1 &'"
 docker run --rm -v \"${PWD}:/src\" --entrypoint bash pulmonary_kernel_builder:latest -c \"$cmd\"
```

> **注意**: 编译产物位于根目录 `Pulmonary` (Docker 直接输出在根目录) 而非 `build-arm` 时，请检查挂载路径。

### 3. 核心启动脚本 (`/root/run_pulmonary.sh`) 模板

针对 A133 1200x800 分辨率，需要特别处理库路径和渲染器：

```bash
#!/bin/sh
# 加载 Qt 环境变量
. /usr/helperboard/qt_env.sh

# 解决库引用和渲染问题
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:$LD_LIBRARY_PATH
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QUICK_BACKEND=software  # 必选：解决 GPU 插件不支持 OpenGL Context 的问题
export QML2_IMPORT_PATH=/usr/helperboard/qt/qml

cd /root/Pulmonary/bin
# 清理旧进程并启动
killall -9 Pulmonary 2>/dev/null
exec ./Pulmonary > /tmp/pulmonary.log 2>&1
```

### 4. 常见问题记录 (A133)

- **Library Missing**: 报错缺少 `libQt5XXX.so`。**解决**: 在 `LD_LIBRARY_PATH` 中包含 `/usr/helperboard/qt/lib`。
- **OpenGL Error**: 报错 `This plugin does not support createPlatformOpenGLContext`。**解决**: 设置 `export QT_QUICK_BACKEND=software` 以使用软件渲染，或确保 `eglfs` 插件配置正确。
- **FB Missing**: 报错 `/dev/fb0` 无法开启。**解决**: 确认 `linuxfb` 驱动已加载，且具有 `root` 权限。

校验成功：
可通过 `ps aux | grep Pulmonary` 查看进程是否存在。
可通过 `tail /tmp/pulmonary.log` 确认没有 QML 加载错误。

---

## 五、串口部署 (USB TTL) — 无网络时

文件通过 `rz/sz` (ZMODEM) 协议传输。板子上已安装 `/usr/bin/rz`。

**注意：文件过大（>10MB）时非常慢，串口波特率 115200 只有约 11KB/s。**

### 部署程序（约 450KB，~40秒）

```python
import serial, os, time

def serial_deploy(local_file, remote_dir):
    ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=1)
    ser.write(b'\n')
    time.sleep(0.5)
    ser.read_all()
  
    # 准备目录并启动 rz
    ser.write(f'mkdir -p {remote_dir} && cd {remote_dir} && rz\n'.encode())
    time.sleep(0.5)
    ser.close()
  
    # 使用 sz 发送
    os.system(f"sz -b -O {local_file} < /dev/ttyUSB0 > /dev/ttyUSB0")
  
    # 验证
    time.sleep(1)
    ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=2)
    ser.write(b'\n')
    time.sleep(0.5)
    ser.write(f'ls -lh {remote_dir}/{os.path.basename(local_file)}\n'.encode())
    time.sleep(1)
    print(ser.read_all().decode('utf-8', errors='ignore'))
    ser.close()

# 部署主程序
serial_deploy(
    "/home/zengbocai/Pulmonary_1200x800/build-arm/Pulmonary",
    "/root/Pulmonary/bin"
)
```

---

## 六、板子远程目录结构

```
/root/Pulmonary/bin/
├── Pulmonary                    # 主程序 (ARM64)
├── ats26_hardcoded_curves.json  # ATS26 曲线数据
└── config.ini                   # 配置文件

/usr/helperboard/qt/lib/fonts/
├── SourceHanSansCN-Regular.ttf  # 思源黑体 (中文)
└── wqy-zenhei.ttc               # 文泉驿正黑 (中文备用)

/root/run_pulmonary.sh           # 启动脚本
/etc/init.d/rcS                  # 开机自启（已修改）
```

---

## 七、启动脚本 `/root/run_pulmonary.sh`

```bash
#!/bin/sh
# Pulmonary 肺功能检测程序自启脚本
sleep 2

. /usr/helperboard/qt_env.sh
export QT_QPA_FONTDIR=/usr/helperboard/qt/lib/fonts
export QT_QPA_EGLFS_INTEGRATION=none
export QML2_IMPORT_PATH=/usr/helperboard/qt/qml

cd /root/Pulmonary/bin
exec ./Pulmonary -platform linuxfb:fb=/dev/fb0 > /tmp/pulmonary.log 2>&1
```

开机自启在 `/etc/init.d/rcS` 末尾（第 67 行）：

```bash
/root/run_pulmonary.sh &
```

---

## 八、开机 WiFi 连接

板子当前已连接的 WiFi 会在重启后自动重连（NetworkManager 管理）。

若需手动连接新 WiFi：

```bash
# SSH 或串口执行
nmcli dev wifi connect '你的WiFi名' password '密码'

# 查看 IP
nmcli -g IP4.ADDRESS dev show p2p0
```

---

## 九、常见问题排查

### 文字不显示（方块/空白）

```bash
# 检查字体目录
ssh root@192.168.5.63 "ls /usr/helperboard/qt/lib/fonts/"

# 重新上传字体
sshpass -p 'szbaijie' scp /home/zengbocai/rootfs/usr/share/fonts/SourceHanSansCN-Regular.ttf \
  root@192.168.5.63:/usr/helperboard/qt/lib/fonts/
```

### 新旧程序切换闪烁

原因：`/etc/init.d/rcS` 中旧程序 `/Mazui_main` 未被替换。

```bash
# 检查
grep -n 'Mazui\|Pulmonary' /etc/init.d/rcS
# 应只有：/root/run_pulmonary.sh &

# 修复（如被恢复）
sed -i 's|/Mazui_main \&|/root/run_pulmonary.sh \&|g' /etc/init.d/rcS
```

### 查看程序运行日志

```bash
ssh root@192.168.5.63 "tail -50 /tmp/pulmonary.log"
```

### 手动停止并重启程序

```bash
ssh root@192.168.5.63 "killall Pulmonary && nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"
```

### 缺少动态库

```bash
# 检查
ssh root@192.168.5.63 "ldd /root/Pulmonary/bin/Pulmonary | grep 'not found'"

# 从 host 上传缺失的库
sshpass -p 'szbaijie' scp /path/to/libXXX.so.5 root@192.168.5.63:/usr/lib/
ssh root@192.168.5.63 "ldconfig"
```
