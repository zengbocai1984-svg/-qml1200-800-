#!/bin/bash
IP="192.168.9.51"
PASS="szbaijie"
USER="root"
# Check both potential build paths, adjust as necessary if structure differs
BUILD_PATH="../build-Pulmonary-helperboard_a133-Debug/Pulmonary"

if [ ! -f "$BUILD_PATH" ]; then
    echo "Build artifact not found at $BUILD_PATH"
    echo "Checking current directory..."
    if [ ! -f "Pulmonary" ]; then
         echo "Error: Pulmonary binary not found."
         exit 1
    fi
else
    echo "Copying latest binary from build directory..."
    cp "$BUILD_PATH" ./Pulmonary
fi

echo "Deploying to $IP..."

# Check connectivity
ping -c 1 -W 2 "$IP" > /dev/null
if [ $? -ne 0 ]; then
    echo "Error: Device $IP not reachable."
    exit 1
fi

# Create directory in /data/local/tmp
echo "Creating directory /data/local/tmp/Pulmonary..."
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no "$USER@$IP" "mkdir -p /data/local/tmp/Pulmonary"

# Scp files
echo "Transferring files..."
sshpass -p "$PASS" scp -o StrictHostKeyChecking=no Pulmonary ats26_hardcoded_curves.json run_pulmonary.sh "$USER@$IP:/data/local/tmp/Pulmonary/"

# Chmod
echo "Setting permissions..."
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no "$USER@$IP" "chmod +x /data/local/tmp/Pulmonary/Pulmonary /data/local/tmp/Pulmonary/run_pulmonary.sh"

echo "Deployment successful to /data/local/tmp/Pulmonary/"
echo "To run: ssh root@$IP 'cd /data/local/tmp/Pulmonary && ./run_pulmonary.sh'"
