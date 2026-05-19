#!/bin/bash
# A133 board
IP="${BOARD_IP:-192.168.0.207}"
PASS="szbaijie"
USER="root"
SSH="sshpass -p $PASS ssh -o StrictHostKeyChecking=no $USER@$IP"
SCP="sshpass -p $PASS scp -o StrictHostKeyChecking=no"

echo "[1/5] ?? sshpass..."
apt-get update > /dev/null 2>&1
apt-get install -y sshpass openssh-client > /dev/null 2>&1

echo "[2/5] ??????..."
$SSH "killall -9 Pulmonary 2>/dev/null || true; killall -9 AR700 2>/dev/null || true; mkdir -p /root/Pulmonary/bin /usr/helperboard/qt/lib/fonts"

echo "[3/5] ??????????..."
$SCP /src/build-arm/Pulmonary $USER@$IP:/root/Pulmonary/bin/
$SCP /src/config.ini /src/ats26_hardcoded_curves.json $USER@$IP:/root/Pulmonary/bin/

echo "[4/5] ?????????..."
$SSH "cat > /root/run_pulmonary.sh << 'EOF'
#!/bin/sh
# Pulmonary Startup Script for A133 (1200x800)

# ???? Qt ????
if [ -f /usr/helperboard/qt_env.sh ]; then
    . /usr/helperboard/qt_env.sh
fi

# ??????????
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:/usr/lib/aarch64-linux-gnu:\$LD_LIBRARY_PATH
export QT_QPA_FONTDIR=/usr/helperboard/qt/lib/fonts
export QML2_IMPORT_PATH=/usr/helperboard/qt/qml
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QUICK_BACKEND=software
export QT_QPA_FB_TSLIB=1

# ???? (?????????????)
# export QT_DEBUG_PLUGINS=1

cd /root/Pulmonary/bin
echo \"[$(date)] Starting Pulmonary...\"
killall -9 AR700 2>/dev/null
killall -9 Pulmonary 2>/dev/null
exec ./Pulmonary -platform linuxfb:fb=/dev/fb0 > /tmp/pulmonary.log 2>&1
EOF
chmod +x /root/run_pulmonary.sh"

echo "[5/5] ???????..."
$SSH "nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"
sleep 3
$SSH "ps aux | grep Pulmonary | grep -v grep"
echo "--- /tmp/pulmonary.log ---"
$SSH "tail -n 20 /tmp/pulmonary.log"
