@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Update or repair an existing install. The player's config.ini is kept.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Action Update %*
exit /b %errorlevel%
