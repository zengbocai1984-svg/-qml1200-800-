# ==============================================================================
# build-arm.ps1 - Pulmonary A133 (aarch64) 一键交叉编译脚本 (Windows PowerShell)
# ==============================================================================
# 用法:
#   .\build-arm.ps1              正常增量编译
#   $env:CLEAN_BUILD=1; .\build-arm.ps1    清空重编
#   docker rmi pulmonary-arm-builder; .\build-arm.ps1   强制重建镜像
# ==============================================================================

$ErrorActionPreference = "Stop"

$ImageName = "pulmonary-arm-builder"
$ProjectDir = $PSScriptRoot  # 脚本所在目录即项目根目录
$DockerDir  = Join-Path $ProjectDir "docker"

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "  Pulmonary A133 Cross-Compile (Windows)"    -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

# ── 1. 检查 toolchain 文件 ─────────────────────────────────────────────────────
$ToolchainFile = Join-Path $DockerDir "toolchain"
if (-not (Test-Path $ToolchainFile)) {
    Write-Host "[ERROR] 工具链文件不存在: $ToolchainFile" -ForegroundColor Red
    Write-Host "        请将 toolchain 文件复制到 docker\ 目录下。" -ForegroundColor Yellow
    exit 1
}
Write-Host "[OK]  toolchain 文件: $ToolchainFile"

# ── 2. 检查 Docker 是否运行 ────────────────────────────────────────────────────
try {
    docker info | Out-Null
} catch {
    Write-Host "[ERROR] Docker 未运行，请先启动 Docker Desktop。" -ForegroundColor Red
    exit 1
}
Write-Host "[OK]  Docker 正在运行"

# ── 3. 构建镜像（镜像不存在时才构建）──────────────────────────────────────────
$ImageExists = docker images -q $ImageName 2>$null
if (-not $ImageExists) {
    Write-Host ""
    Write-Host "[INFO] 首次构建 Docker 镜像（约 5-10 分钟）..." -ForegroundColor Yellow
    docker build -t $ImageName $DockerDir
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] docker build 失败！" -ForegroundColor Red
        exit 1
    }
    Write-Host "[OK]  镜像构建完成: $ImageName" -ForegroundColor Green
} else {
    Write-Host "[OK]  使用已有镜像: $ImageName"
}

# ── 4. 准备环境变量 ────────────────────────────────────────────────────────────
$CleanBuild = if ($env:CLEAN_BUILD) { $env:CLEAN_BUILD } else { "0" }

# ── 5. 运行容器编译 ────────────────────────────────────────────────────────────
Write-Host ""
Write-Host "[INFO] 启动编译容器..." -ForegroundColor Yellow

# 使用正斜杠路径（Docker 需要）
$MountPath = $ProjectDir.Replace('\', '/')

docker run --rm `
    -v "${MountPath}:/src" `
    -e CLEAN_BUILD=$CleanBuild `
    $ImageName

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "[ERROR] 编译失败！" -ForegroundColor Red
    exit 1
}

# ── 6. 结果 ───────────────────────────────────────────────────────────────────
$OutputBin = Join-Path $ProjectDir "build-arm\Pulmonary"
Write-Host ""
Write-Host "============================================" -ForegroundColor Green
Write-Host "  编译成功！" -ForegroundColor Green
Write-Host "  输出文件: build-arm\Pulmonary" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Green
Write-Host ""
Write-Host "部署命令 (替换 <板子IP>):" -ForegroundColor Cyan
Write-Host "  scp .\build-arm\Pulmonary root@<板子IP>:/root/Pulmonary/bin/"
Write-Host "  ssh root@<板子IP> `"killall Pulmonary; nohup /root/run_pulmonary.sh > /dev/null 2>&1 &`""
