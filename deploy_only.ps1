# deploy_only.ps1
$IP = "192.168.0.241"
$SSH_PASS = "szbaijie"
$PROJECT_ROOT = $PSScriptRoot
$REMOTE_DIR = "/root/Pulmonary/bin"

$DiskPrefix = $PROJECT_ROOT.Substring(0, 1).ToLower()
$SubPath = $PROJECT_ROOT.Substring(2).Replace('\', '/')
$WSL_PATH = "/mnt/${DiskPrefix}${SubPath}"

Write-Host "Target WSL path: $WSL_PATH"

$Cmd1 = "sshpass -p '$SSH_PASS' scp -o StrictHostKeyChecking=no $WSL_PATH/Pulmonary root@${IP}:${REMOTE_DIR}/"
$Cmd2 = "sshpass -p '$SSH_PASS' scp -o StrictHostKeyChecking=no $WSL_PATH/ats26_hardcoded_curves.json root@${IP}:${REMOTE_DIR}/"

Write-Host "Running Cmd1: $Cmd1"
wsl -u root -d Ubuntu bash -c "$Cmd1"
if ($LASTEXITCODE -ne 0) { Write-Host "Cmd1 failed" }

Write-Host "Running Cmd2: $Cmd2"
wsl -u root -d Ubuntu bash -c "$Cmd2"
if ($LASTEXITCODE -ne 0) { Write-Host "Cmd2 failed" }

$RestartCmd = "sshpass -p '$SSH_PASS' ssh -o StrictHostKeyChecking=no root@${IP} 'chmod +x ${REMOTE_DIR}/Pulmonary; killall Pulmonary 2>/dev/null; nohup /root/run_pulmonary.sh > /tmp/pulmonary.log 2>&1 &'"
wsl -u root -d Ubuntu bash -c "$RestartCmd"
if ($LASTEXITCODE -ne 0) { Write-Host "Restart failed" } else { Write-Host "Success!" }
