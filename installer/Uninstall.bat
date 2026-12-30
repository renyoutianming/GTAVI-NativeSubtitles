@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Remove GtaNativeSub after a verified backup. Asks for confirmation.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Action Uninstall %*
exit /b %errorlevel%
