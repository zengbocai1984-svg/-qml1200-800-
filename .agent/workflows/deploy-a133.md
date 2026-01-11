---
description: 部署 Pulmonary 程序到 A133 板子
---

# 部署 Pulmonary 到 A133 板子

## 板子信息

- **IP 地址**: 192.168.1.68
- **SSH 用户**: root
- **SSH 密码**: szbaijie
- **远程目录**: /root/Pulmonary/bin/

## 部署步骤

### 1. 确保项目已编译

在 Qt Creator 中使用 `helperboard_a133` Kit 编译项目，或确认 `Pulmonary` 二进制文件存在。

### 2. 上传程序和配置文件

// turbo

```bash
cd /home/zengbocai/Desktop/Pulmonary
sshpass -p 'szbaijie' scp Pulmonary ats26_hardcoded_curves.json root@192.168.1.68:/root/Pulmonary/bin/
```

### 3. 设置执行权限

// turbo

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "chmod +x /root/Pulmonary/bin/Pulmonary"
```

### 4. 停止老程序 (如果有)

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "killall Mazui_main Pulmonary 2>/dev/null"
```

### 5. 启动程序

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:\$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=/usr/helperboard/qt/plugins/platforms
export QT_PLUGIN_PATH=/usr/helperboard/qt/plugins
/root/Pulmonary/bin/Pulmonary -platform linuxfb:fb=/dev/fb0 &
"
```

### 6. 验证程序运行

// turbo

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "ps aux | grep Pulmonary | grep -v grep"
```

## 关闭程序

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "killall Pulmonary"
```

## 常见问题

### 字体警告

如果出现字体警告，运行：

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "mkdir -p /usr/local/Qt-5.12.12/lib/fonts && cp /usr/share/fonts/*.ttf /usr/local/Qt-5.12.12/lib/fonts/"
```

### 程序不显示

确保停止其他 GUI 程序：

```bash
sshpass -p 'szbaijie' ssh root@192.168.1.68 "killall Mazui_main"
```
