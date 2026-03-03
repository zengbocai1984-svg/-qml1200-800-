#!/bin/bash
# ?? 192.168.0.241 (A133)
IP="192.168.0.241"
PASS="szbaijie"
USER="root"
SSH="sshpass -p $PASS ssh -o StrictHostKeyChecking=no $USER@$IP"
SCP="sshpass -p $PASS scp -o StrictHostKeyChecking=no"

echo "[1/4] ?? sshpass..."
apt-get update > /dev/null 2>&1
apt-get install -y sshpass > /dev/null 2>&1

echo "[2/4] ???????????..."
$SSH "mkdir -p /root/Pulmonary/bin && killall -9 Pulmonary 2>/dev/null; true"

echo "[3/4] ?????????..."
$SCP /src/build-arm/Pulmonary $USER@$IP:/root/Pulmonary/bin/
$SCP /src/config.ini $USER@$IP:/root/Pulmonary/bin/
$SCP /src/ats26_hardcoded_curves.json $USER@$IP:/root/Pulmonary/bin/
$SCP /src/run_pulmonary.sh $USER@$IP:/root/

echo "[4/4] ?????????..."
$SSH "chmod +x /root/Pulmonary/bin/Pulmonary /root/run_pulmonary.sh && nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"

echo "==== ???? ===="
$SSH "ps aux | grep Pulmonary | grep -v grep"