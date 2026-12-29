@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
echo GtaNativeSub installer
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
