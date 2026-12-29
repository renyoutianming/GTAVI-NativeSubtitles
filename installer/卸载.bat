@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
echo GtaNativeSub uninstaller
echo Preview by default. Add -Execute to back up and recycle installed files.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
