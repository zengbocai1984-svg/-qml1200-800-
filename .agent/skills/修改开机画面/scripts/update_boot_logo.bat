@echo off
setlocal

if "%~1"=="" (
    echo Usage: update_boot_logo.bat ^<image_path^> [board_ip]
    exit /b 1
)

set IMAGE_PATH=%~1
set BOARD_IP=%~2
if "%BOARD_IP%"=="" set BOARD_IP=192.168.5.63

set SCRIPT_DIR=%~dp0
set OUTPUT_BMP=%SCRIPT_DIR%..\..\..\..\Resources\bootlogo.bmp

echo [*] Converting %IMAGE_PATH% to 32-bit BMP (1280x800)...
py %SCRIPT_DIR%convert_to_32bit.py "%IMAGE_PATH%" "%OUTPUT_BMP%"
if errorlevel 1 (
    echo [!] Conversion failed.
    exit /b 1
)

echo [*] Pushing to board %BOARD_IP% via ADB...
adb push "%OUTPUT_BMP%" /tmp/bootlogo.bmp
if errorlevel 1 (
    echo [!] ADB push failed.
    exit /b 1
)

echo [*] Updating boot logo on board...
adb shell "/usr/bin/szbaijie_logo_update /tmp/bootlogo.bmp"
if errorlevel 1 (
    echo [!] Board update tool failed.
    exit /b 1
)

echo [OK] Boot logo updated successfully.
pause
