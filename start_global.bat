@echo off
title ESP32-CAM Global Launcher

echo =====================================================
echo   ESP32-CAM Robot - Global Access Launcher
echo =====================================================
echo.
echo Step 1: Starting header-stripping proxy...
start "ESP32-CAM Proxy" cmd /k python "c:\Users\mkart\Documents\PlatformIO\Projects\LAN_survilance_car\proxy.py"

echo Waiting for proxy to start...
timeout /t 3 /nobreak > nul

echo Step 2: Starting Cloudflare tunnel to proxy...
echo.
echo =====================================================
echo   YOUR GLOBAL LINK WILL APPEAR BELOW:
echo =====================================================
echo.

"C:\Program Files (x86)\cloudflared\cloudflared.exe" tunnel --url http://127.0.0.1:8080
