---
name: Docker 交叉编译环境 (A133 aarch64)
description: 使用 Docker 容器在 Windows 11 / Linux / Mac 上对 Pulmonary 项目进行 A133 (aarch64) 交叉编译，无需在宿主机安装任何 ARM 工具链。
---

# Docker 交叉编译环境配置指南

本 Skill 记录了如何将 Pulmonary 项目的 A133 (aarch64) 交叉编译环境封装进 Docker 镜像，使其在 **Windows 11 / Linux / Mac** 上均可一键编译出 ARM64 二进制并部署到板子。

## 一、背景与工具链信息

交叉编译依赖以下两个核心工具（原始路径在 Linux 宿主机上）：

| 工具 | 原始 Linux 路径 |
|------|----------------|
| gcc-linaro 交叉编译器 | `/home/zengbocai/Desktop/a133/out/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/` |
| Qt 5.12.12 ARM qmake | `...gcc-linaro.../aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake` |
| 板子目标架构 | `aarch64` (Allwinner A133, Ubuntu 22.04) |
| 板子 Qt 版本 | Qt 5.12.12 |

> **关键发现**：Qt ARM 库就在 gcc-linaro 目录的内部，因此**只需打包一个 tar 文件**（`toolchain.tar.gz`，整个 gcc-linaro 目录，原始 1.8G，压缩后约 700MB）。

## 二、首次准备：打包工具链（只做一次）

在 Linux 宿主机上执行：

```bash
# 打包整个工具链目录（gcc-linaro 内已包含 Qt ARM 库）
cd /home/zengbocai/Desktop/a133/out
tar czf /home/zengbocai/Pulmonary_1200x800/docker/toolchain.tar.gz \
    gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/

# 预计耗时 2-5 分钟，压缩后约 700MB
```

打包完成后，将 `docker/toolchain.tar.gz` 复制到 Windows 机器上（通过 U 盘、网络共享或 `scp`）：

```powershell
# Windows PowerShell：从 Linux 机器拷贝（替换 IP）
scp user@<linux-ip>:/home/zengbocai/Pulmonary_1200x800/docker/toolchain.tar.gz .\docker\
```

> **注意**：`toolchain.tar.gz` 已在 `.gitignore` 中排除，不会提交到 git。

## 三、项目文件结构（已生成）

```
Pulmonary_1200x800/
├── docker/
│   ├── Dockerfile                 ← Docker 镜像定义 ✅ 已生成
│   ├── build-entrypoint.sh        ← 容器内编译脚本 ✅ 已生成
│   └── toolchain.tar.gz           ← 工具链压缩包（需手动生成，不提交 git）
├── build-arm/                     ← ARM 编译输出（Docker 挂载写入）
│   └── Pulmonary                  ← ARM64 二进制
├── build-arm.sh                   ← Linux/WSL2 一键编译脚本 ✅ 已生成
└── build-arm.ps1                  ← Windows PowerShell 一键编译脚本 ✅ 已生成
```

## 四、Dockerfile（已生成）

路径：`docker/Dockerfile`

关键环境变量（已根据实际路径配置）：

```
CROSS_TOOLS=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu
QMAKE_ARM=${CROSS_TOOLS}/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
PATH=${CROSS_TOOLS}/bin:$PATH
```

## 五、日常使用命令

### Linux / WSL2

```bash
# 正常增量编译
./build-arm.sh

# 清空重编
CLEAN_BUILD=1 ./build-arm.sh

# 强制重建 Docker 镜像（工具链更新后）
docker rmi pulmonary-arm-builder && ./build-arm.sh
```

### Windows PowerShell

```powershell
# 正常增量编译
.\build-arm.ps1

# 清空重编
$env:CLEAN_BUILD=1; .\build-arm.ps1

# 强制重建 Docker 镜像
docker rmi pulmonary-arm-builder; .\build-arm.ps1
```

### 编译后部署到板子

```bash
# Linux/WSL2
scp build-arm/Pulmonary root@<板子IP>:/root/Pulmonary/bin/
ssh root@<板子IP> "killall Pulmonary; nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"
```

```powershell
# Windows PowerShell（需安装 OpenSSH）
scp .\build-arm\Pulmonary root@<板子IP>:/root/Pulmonary/bin/
ssh root@<板子IP> "killall Pulmonary; nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"
```

## 六、Windows 11 安装 Docker Desktop

1. 下载 [Docker Desktop for Windows](https://www.docker.com/products/docker-desktop/)
2. 安装时选择 **"Use WSL 2 instead of Hyper-V"**（推荐，性能更好）
3. 安装完成后启动 Docker Desktop，等待底部状态栏变绿
4. 验证：`docker --version`

## 七、首次完整流程（Windows 端）

```
1. git clone 或复制项目到 Windows
2. 从 Linux 拷贝 toolchain.tar.gz 到 docker\ 目录
3. 打开 PowerShell，cd 进项目根目录
4. 运行 .\build-arm.ps1
   → 自动 docker build（首次约 5-10 分钟）
   → 自动 docker run 执行 qmake + make（约 2-5 分钟）
   → 输出 build-arm\Pulmonary (ELF ARM64)
5. scp 上传到板子，ssh 重启程序
```

## 八、常见问题

### ❌ `exec format error`（容器启动失败）

**原因**：`build-entrypoint.sh` 行尾是 CRLF（Windows 换行符）  
**解决**：VSCode 右下角点击 `CRLF` 改为 `LF` 后保存，然后重建镜像

### ❌ `cannot find qmake` / `No such file`

**原因**：toolchain.tar.gz 解压后路径结构与 QMAKE_ARM 变量不一致  
**解决**：进容器检查实际路径：

```bash
docker run --rm -it pulmonary-arm-builder bash
find /opt -name "qmake" 2>/dev/null
```

然后修正 Dockerfile 中的 `ENV QMAKE_ARM=...`

### ❌ Docker 挂载在 Windows 上路径报错

**解决**：在 PowerShell 中用 `${PWD}` 或 `-v "${ProjectDir}:/src"` 显式引用路径

### ❌ 编译出的二进制在板子上报 `Illegal instruction`

**原因**：交叉编译器与板子 glibc 不兼容  
**解决**：确认使用 gcc-linaro-**5.3.1**，与板子 Ubuntu 22.04 匹配
