@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Online updater (same as Update.bat): downloads the latest release from
rem GitHub, verifies SHA-256 and starts the setup wizard. Use -Proxy when
rem GitHub is blocked, for example:  Update.bat -Proxy http://127.0.0.1:7890
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0update.ps1" %*
if errorlevel 1 pause
exit /b %errorlevel%
