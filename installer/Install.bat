@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Guided install / update / uninstall. The setup detects the game and the
rem launcher's mod folder and asks for confirmation before writing anything.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" %*
exit /b %errorlevel%
