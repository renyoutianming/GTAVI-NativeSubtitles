@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Guided install / update / uninstall (same as Install.bat). The setup
rem detects the game and the launcher mod folder and asks before writing.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" %*
exit /b %errorlevel%
