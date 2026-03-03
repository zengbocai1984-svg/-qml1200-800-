# ==============================================================================
# deploy_to_241.ps1 - Pulmonary A133 (aarch64) Auto Deploy (Windows PowerShell)
# ==============================================================================

$ErrorActionPreference = "Stop"

# Config
$IP = "192.168.0.241"
$SSH_PASS = "szbaijie"
$DOCKER_IMAGE = "pulmonary_kernel_builder:latest"
$PROJECT_ROOT = $PSScriptRoot
$REMOTE_DIR = "/root/Pulmonary/bin"

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "  Pulmonary Auto Deployment (Target: $IP)"    -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan

# ── 1. Compile ───────────────────────────────────────────────────────────────
Write-Host "[1/4] Clean Build (Docker)..." -ForegroundColor Yellow
$LocalPath = $PROJECT_ROOT.Replace('\', '/')

# Build logic: qmake -> make clean -> make
docker run --rm -v "${LocalPath}:/src" $DOCKER_IMAGE bash -c "cd /src && /opt/toolchain/aarch64/bin/qmake Pulmonary.pro CONFIG+=release && make clean && make -j4"

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build stage failed!" -ForegroundColor Red
    exit 1
}

# ── 2. Verify ────────────────────────────────────────────────────────────────
$BinPath = Join-Path $PROJECT_ROOT "Pulmonary"
if (-not (Test-Path $BinPath)) {
    Write-Host "Binary Pulmonary not found in workspace root!" -ForegroundColor Red
    exit 1
}

$FileInfo = Get-Item $BinPath
Write-Host "Build Finished: $($FileInfo.Name) ($($FileInfo.Length / 1MB) MB)" -ForegroundColor Green

# ── 3. Deploy (WSL + sshpass) ────────────────────────────────────────────────
Write-Host "[3/4] Preparing target and uploading..." -ForegroundColor Yellow

# Windows to WSL path conversion for current script project root
$DiskPrefix = $PROJECT_ROOT.Substring(0, 1).ToLower()
$SubPath = $PROJECT_ROOT.Substring(2).Replace('\', '/')
$WSL_PATH = "/mnt/${DiskPrefix}${SubPath}"

# 1. Force stop app on target board
Write-Host "Stopping app on target..."
wsl -u root -d Ubuntu bash -c "sshpass -p '$SSH_PASS' ssh -o StrictHostKeyChecking=no root@${IP} 'killall -9 Pulmonary 2>/dev/null; sleep 1'"

# 2. Upload files
Write-Host "Uploading files to /root/Pulmonary/bin/ ..."
$DeployCmd = "sshpass -p '$SSH_PASS' scp -v -o StrictHostKeyChecking=no $WSL_PATH/Pulmonary $WSL_PATH/ats26_hardcoded_curves.json root@${IP}:${REMOTE_DIR}/"
wsl -u root -d Ubuntu bash -c "$DeployCmd"

if ($LASTEXITCODE -ne 0) {
    Write-Host "File upload failed! Board might be disconnected or files locked." -ForegroundColor Red
    exit 1
}

# ── 4. Restart ────────────────────────────────────────────────────────────────
Write-Host "[4/4] Starting application with environment settings..." -ForegroundColor Yellow

$RestartCmd = "sshpass -p '$SSH_PASS' ssh -o StrictHostKeyChecking=no root@${IP} 'chmod +x ${REMOTE_DIR}/Pulmonary; nohup /root/run_pulmonary.sh > /tmp/pulmonary.log 2>&1 &'"
wsl -u root -d Ubuntu bash -c "$RestartCmd"

Write-Host ""
Write-Host "============================================" -ForegroundColor Green
Write-Host "🚀 Success! New Version Deployed." -ForegroundColor Green
Write-Host "View application logs with: " -ForegroundColor Cyan
Write-Host "  ssh root@$IP 'tail -f /tmp/pulmonary.log'"
Write-Host "============================================" -ForegroundColor Green
