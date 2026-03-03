#!/bin/bash
IP="192.168.0.241"
PASS="szbaijie"
USER="root"
SSH="sshpass -p $PASS ssh -o StrictHostKeyChecking=no $USER@$IP"

echo "[1/2] ?? QML ???? (QT_QUICK_BACKEND=software)..."
$SSH "cat > /root/run_pulmonary.sh << 'EOF'
#!/bin/sh
sleep 1
. /usr/helperboard/qt_env.sh
export LD_LIBRARY_PATH=/usr/helperboard/qt/lib:$LD_LIBRARY_PATH
export QT_QPA_FONTDIR=/usr/helperboard/qt/lib/fonts
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QUICK_BACKEND=software
export QML2_IMPORT_PATH=/usr/helperboard/qt/qml
cd /root/Pulmonary/bin
echo \"Starting Pulmonary (SW rendering)...\"
exec ./Pulmonary > /tmp/pulmonary.log 2>&1
EOF
chmod +x /root/run_pulmonary.sh"

echo "[2/2] ??..."
$SSH "killall -9 Pulmonary 2>/dev/null; nohup /root/run_pulmonary.sh > /dev/null 2>&1 &"

echo "==== ???? ===="
sleep 2
$SSH "ps aux | grep Pulmonary | grep -v grep"
$SSH "tail -n 10 /tmp/pulmonary.log"