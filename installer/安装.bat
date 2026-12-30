@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
echo GtaNativeSub installer (auto-detects launcher when no arguments are given)
echo Tip: add -DryRun to preview first; -SearchRoot "path" narrows detection.
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
