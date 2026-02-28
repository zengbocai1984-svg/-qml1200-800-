---
description: 部署 Pulmonary 程序到 A133 板子
---

# 部署 Pulmonary 到 A133 板子

> 详细文档请参考 skill: `.agent/skills/a133-deployment/SKILL.md`

## 板子信息

| 项目 | 值 |
|------|-----|
| **当前 WiFi IP** | 不固定，部署前通过串口查询（见下方说明） |
| **SSH 用户名** | `root` |
| **SSH 密码** | `szbaijie` |
| **串口设备** | `/dev/ttyUSB0`，波特率 115200 |
| **WiFi SSID** | 根据现场环境填写，不固定 |
| **WiFi 密码** | 根据现场环境填写，不固定 |
| **远程目录** | `/root/Pulmonary/bin/` |
| **启动脚本** | `/root/run_pulmonary.sh` |

## 部署步骤 (SSH WiFi 方式 — 推荐)

### 1. 交叉编译 ARM64 版本

// turbo

```bash
cd /home/zengbocai/Pulmonary_1200x800/build-arm && make -j4 2>&1 | tail -5
```

### 2. 确认 IP 并停止旧进程

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.5.63 "killall Pulmonary 2>/dev/null; echo OK"
```

### 3. 上传程序和配置文件

// turbo

```bash
sshpass -p 'szbaijie' scp -o StrictHostKeyChecking=no \
  /home/zengbocai/Pulmonary_1200x800/build-arm/Pulmonary \
  /home/zengbocai/Pulmonary_1200x800/ats26_hardcoded_curves.json \
  /home/zengbocai/Pulmonary_1200x800/config.ini \
  root@192.168.5.63:/root/Pulmonary/bin/
```

### 4. 设置权限并启动

// turbo

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.5.63 \
  "chmod +x /root/Pulmonary/bin/Pulmonary && nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"
```

### 5. 验证程序运行

// turbo

```bash
sleep 3 && sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.5.63 \
  "ps aux | grep Pulmonary | grep -v grep && echo '✅ 运行中'"
```

---

## 查看运行日志

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.5.63 "tail -30 /tmp/pulmonary.log"
```

## 停止程序

```bash
sshpass -p 'szbaijie' ssh -o StrictHostKeyChecking=no root@192.168.5.63 "killall Pulmonary"
```

## 上传字体（首次或字体丢失时）

```bash
sshpass -p 'szbaijie' scp -o StrictHostKeyChecking=no \
  /home/zengbocai/rootfs/usr/share/fonts/SourceHanSansCN-Regular.ttf \
  /home/zengbocai/rootfs/dragonboard/fonts/wqy-zenhei.ttc \
  root@192.168.5.63:/usr/helperboard/qt/lib/fonts/
```

---

## 串口部署 (无 WiFi 时)

参考 `.agent/skills/a133-deployment/SKILL.md` 第五节。

步骤核心：

1. 板子上执行 `rz` 进入接收等待
2. Host 执行 `sz -b -O <文件> < /dev/ttyUSB0 > /dev/ttyUSB0`
3. 速度约 11KB/s，450KB 程序约需 40 秒

## 查看板子 IP（串口）

```bash
echo -e "\nnmcli -g IP4.ADDRESS dev show p2p0\n" > /dev/ttyUSB0 && sleep 2 && timeout 3 cat /dev/ttyUSB0
```
