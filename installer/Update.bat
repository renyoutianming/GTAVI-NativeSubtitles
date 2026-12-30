@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub updater
rem Online updater: asks GitHub for the latest release, downloads and verifies
rem it, then starts the package's setup wizard. Works without the game.
rem Use a proxy when GitHub is blocked:
rem   Update.bat -Proxy http://127.0.0.1:7890
rem Other switches: -Check  -DownloadOnly  -Apply  -All  -Language zh-Hans
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0update.ps1" %*
if errorlevel 1 pause
exit /b %errorlevel%
