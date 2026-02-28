---
name: Pulmonary A133 板子部署技能
description: 标准化部署 Pulmonary (1200x800 QML版本) 到 HelperA333 板子的完整流程，支持 SSH (WiFi) 和串口 (USB TTL) 两种方式。
---

# Pulmonary A133 板子部署 (标准操作手册)

## 一、板子基本信息

| 项目 | 值 |
|------|-----|
| 板子型号 | Allwinner A133 (HelperA333) |
| 操作系统 | Ubuntu 22.04.4 LTS (aarch64) |
| Qt 版本 | Qt 5.12.12 (交叉编译) |
| 显示方式 | linuxfb (`/dev/fb0`) 或 EGLFS |
| 屏幕分辨率 | 1200x800 |
| **SSH/串口用户名** | `root` |
| **SSH/串口密码** | `szbaijie` |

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

**已知 WiFi 信息：**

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

**测试 SSH 连接（替换 <IP>）：**

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@<IP> "echo SSH连接成功"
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

## 三、交叉编译

### 环境信息

| 项目 | 路径 |
|------|------|
| 交叉编译器 | `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++` |
| Qt ARM qmake (新) | `/home/zengbocai/Desktop/a133/out/.../qt5.12.12-aarch64-new/bin/qmake` |
| Build 目录 | `/home/zengbocai/Pulmonary_1200x800/build-arm/` |

### 编译步骤

```bash
# 1. 创建 build 目录（首次）
mkdir -p /home/zengbocai/Pulmonary_1200x800/build-arm

# 2. 运行 ARM64 qmake
cd /home/zengbocai/Pulmonary_1200x800/build-arm
/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake ../Pulmonary.pro CONFIG+=release

# 3. 编译
make -j4

# 4. 验证架构（应显示 ARM aarch64）
file build-arm/Pulmonary
```

---

## 四、SSH 部署 (WiFi) — 推荐

适用于板子已联网的情况，速度快（秒级完成）。

```bash
BOARD="root@192.168.5.63"      # 板子 IP，可能变化
PASS="szbaijie"
BOARD_DIR="/root/Pulmonary/bin"
FONT_DIR="/usr/helperboard/qt/lib/fonts"
BUILD_DIR="/home/zengbocai/Pulmonary_1200x800/build-arm"

# 1. 准备远程目录 & 停止旧进程
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no "$BOARD" \
  "mkdir -p $BOARD_DIR $FONT_DIR && killall Pulmonary 2>/dev/null; true"

# 2. 上传程序
sshpass -p "$PASS" scp -o StrictHostKeyChecking=no \
  $BUILD_DIR/Pulmonary "$BOARD:$BOARD_DIR/"

# 3. 上传配置文件
sshpass -p "$PASS" scp -o StrictHostKeyChecking=no \
  /home/zengbocai/Pulmonary_1200x800/ats26_hardcoded_curves.json \
  /home/zengbocai/Pulmonary_1200x800/config.ini \
  "$BOARD:$BOARD_DIR/"

# 4. 上传字体（首次部署或字体丢失时）
sshpass -p "$PASS" scp -o StrictHostKeyChecking=no \
  /home/zengbocai/rootfs/usr/share/fonts/SourceHanSansCN-Regular.ttf \
  "$BOARD:$FONT_DIR/"
sshpass -p "$PASS" scp -o StrictHostKeyChecking=no \
  /home/zengbocai/rootfs/dragonboard/fonts/wqy-zenhei.ttc \
  "$BOARD:$FONT_DIR/"

# 5. 设置权限并启动
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no "$BOARD" \
  "chmod +x $BOARD_DIR/Pulmonary && nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"

echo "✅ 部署完成"
```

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
