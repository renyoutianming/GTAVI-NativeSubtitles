@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
echo GtaNativeSub clean reinstall
echo Preview by default. Add -Execute to perform backup, cleanup and reinstall.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0reinstall.ps1" %*
echo.
pause
