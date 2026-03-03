#!/bin/bash
# ???????????
IP="192.168.0.241"
PASS="szbaijie"
USER="root"
SSH="sshpass -p $PASS ssh -o StrictHostKeyChecking=no $USER@$IP"
SCP="sshpass -p $PASS scp -o StrictHostKeyChecking=no"

echo "[1/3] ?????? run_pulmonary.sh ?????..."
$SSH "cat > /root/run_pulmonary.sh << 'EOF'
#!/bin/sh
# Pulmonary Startup Script
sleep 1

# ??????
. /usr/helperboard/qt_env.sh
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:\$LD_LIBRARY_PATH
export QT_QPA_FONTDIR=/usr/helperboard/qt/lib/fonts
export QT_QPA_EGLFS_INTEGRATION=none
export QML2_IMPORT_PATH=/usr/helperboard/qt/qml
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
# (??) ?? EGL ????? export QT_QUICK_BACKEND=software

cd /root/Pulmonary/bin
echo \"Starting Pulmonary...\"
exec ./Pulmonary > /tmp/pulmonary.log 2>&1
EOF
chmod +x /root/run_pulmonary.sh"

echo "[2/3] ??????..."
$SCP /src/build-arm/Pulmonary $USER@$IP:/root/Pulmonary/bin/

echo "[3/3] ????..."
$SSH "killall -9 Pulmonary 2>/dev/null; nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"

echo "==== ??????? ===="
$SSH "cat /tmp/pulmonary.log"