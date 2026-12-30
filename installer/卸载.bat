@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Uninstall (same as Uninstall.bat): verified backup, then the mod files go
rem to the Recycle Bin after confirmation.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Action Uninstall %*
exit /b %errorlevel%
