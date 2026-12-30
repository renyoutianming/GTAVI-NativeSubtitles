@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub updater
rem This file is installed inside the mod folder as GtaNativeSub\update.bat.
rem It downloads the latest release (optionally through a proxy) and starts
rem the setup wizard of the new package.
rem   update.bat -Proxy http://127.0.0.1:7890
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0installer\update.ps1" %*
if errorlevel 1 pause
exit /b %errorlevel%
