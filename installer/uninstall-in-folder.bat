@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem This file is installed inside the mod folder as GtaNativeSub\uninstall.bat.
rem It removes the mod after a verified backup once the user confirms.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0installer\setup.ps1" -Action Uninstall %*
exit /b %errorlevel%
