# A133 板子部署指南

## 板子信息

| 项目 | 值 |
|------|------|
| 板子型号 | HelperBoard A133 |
| IP 地址 | 192.168.1.68 |
| SSH 用户名 | root |
| SSH 密码 | szbaijie |
| 屏幕分辨率 | 1920x1200 |
| Qt 版本 | Qt 5.12.12 |

## 目录结构

### 板子端

```
/root/Pulmonary/bin/
├── Pulmonary                    # 主程序
├── ats26_hardcoded_curves.json  # ATS26 曲线配置
└── run_pulmonary.sh             # 启动脚本

/usr/helperboard/qt/             # Qt 库目录
├── lib/                         # Qt 库文件
└── plugins/                     # Qt 插件

/usr/local/Qt-5.12.12/lib/fonts/ # Qt 字体目录
├── LiberationSans-Regular.ttf
└── SourceHanSansCN-Regular.ttf
```

## Qt Creator Kit 配置

### Kit 名称: helperboard_a133

| 配置项 | 值 |
|--------|------|
| Qt 版本 | Qt 5.12.12 (qt5.12.12-aarch64) |
| 编译器 (C) | aarch64-linux-gnu-gcc |
| 编译器 (C++) | aarch64-linux-gnu-g++ |
| 目标架构 | ARM aarch64 |
| Sysroot | /opt/helperboard/a133/sysroot (如果配置了) |

### 编译输出

- 构建目录: `build-Pulmonary-helperboard_a133-Debug`
- 输出文件: `Pulmonary` (ELF 64-bit ARM aarch64)

## 部署命令

### 快速部署 (推荐)

```bash
cd /home/zengbocai/Desktop/Pulmonary

# 上传程序和配置文件
sshpass -p 'szbaijie' scp Pulmonary ats26_hardcoded_curves.json root@192.168.1.68:/root/Pulmonary/bin/

# 设置执行权限
sshpass -p 'szbaijie' ssh root@192.168.1.68 "chmod +x /root/Pulmonary/bin/Pulmonary"
```

### 完整部署 (首次或更新启动脚本)

```bash
cd /home/zengbocai/Desktop/Pulmonary

# 创建目录
sshpass -p 'szbaijie' ssh root@192.168.1.68 "mkdir -p /root/Pulmonary/bin"

# 上传所有文件
sshpass -p 'szbaijie' scp Pulmonary ats26_hardcoded_curves.json run_pulmonary.sh root@192.168.1.68:/root/Pulmonary/bin/

# 设置权限
sshpass -p 'szbaijie' ssh root@192.168.1.68 "chmod +x /root/Pulmonary/bin/Pulmonary /root/Pulmonary/bin/run_pulmonary.sh"
```

### 使用部署脚本

```bash
cd /home/zengbocai/Desktop/Pulmonary
bash update_board.sh
```

## 运行程序

### 停止老程序 (如果有)

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "killall Mazui_main 2>/dev/null"
```

### 启动 Pulmonary

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "cd /root/Pulmonary/bin && ./run_pulmonary.sh &"
```

### 手动启动 (带完整环境变量)

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:\$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins
/root/Pulmonary/bin/Pulmonary -platform linuxfb:fb=/dev/fb0 &
"
```

### 停止程序

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "killall Pulmonary"
```

## 调试

### 查看运行状态

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "ps aux | grep Pulmonary"
```

### 查看程序日志

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:\$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins
/root/Pulmonary/bin/Pulmonary -platform linuxfb:fb=/dev/fb0 2>&1
"
```

### 检查显示设备

```bash
sshpass -p 'szbaijie' ssh root@192.168.9.60 "fbset -fb /dev/fb0"
```

## 常见问题

### 1. 字体缺失/文本不显示

如果程序运行没有报错但**文本不显示**，或者出现 `Cannot find font directory` 警告，是因为 Qt 默认字体目录为空。需要将系统字体复制到 Qt 字体目录：

```bash
sshpass -p 'szbaijie' ssh root@192.168.9.60 "
mkdir -p /usr/local/Qt-5.12.12/lib/fonts
cp /usr/share/fonts/* /usr/local/Qt-5.12.12/lib/fonts/
"
```

### 2. 串口权限错误

如果出现 `Permission error while locking the device`，检查串口权限：

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "chmod 666 /dev/ttyS*"
```

### 3. 程序没有显示

- 确保已停止其他占用屏幕的程序 (如 Mazui_main)
- 检查 framebuffer 设备是否正确 (/dev/fb0)

## 网络连接

### SSH 连接

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68
```

### 文件传输

```bash
# 上传
sshpass -p 'szbaijie' scp <本地文件> root@192.168.1.68:<远程路径>

# 下载
sshpass -p 'szbaijie' scp root@192.168.1.68:<远程文件> <本地路径>
```

---
*最后更新: 2026-01-12*
