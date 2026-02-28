#!/bin/bash

# Configuration
PROJECT_NAME="Pulmonary"
BUILD_DIR="../build-Pulmonary-helperboard_a133-Debug"
LOCAL_BINARY="$BUILD_DIR/$PROJECT_NAME"
REMOTE_DIR="/data/local/tmp"
REMOTE_BINARY="$REMOTE_DIR/$PROJECT_NAME"

# check if binary exists
if [ ! -f "$LOCAL_BINARY" ]; then
    echo "Error: Binary not found at $LOCAL_BINARY"
    echo "Please build the project first."
    exit 1
fi

echo "Checking for connected devices..."
adb devices

echo "Pushing $PROJECT_NAME to $REMOTE_DIR..."
adb push "$LOCAL_BINARY" "$REMOTE_DIR/"

if [ $? -eq 0 ]; then
    echo "Push successful."
    echo "Setting execution permissions..."
    adb shell "chmod +x $REMOTE_BINARY"
    
    echo "----------------------------------------"
    echo "To run the application on the board, execute:"
    echo "adb shell $REMOTE_BINARY"
    echo "----------------------------------------"
    echo "Or to run it with environment variables (if needed for Qt):"
    echo "adb shell \"export QT_QPA_PLATFORM=linuxfb && $REMOTE_BINARY\""
else
    echo "Failed to push file. Please check connection."
fi
