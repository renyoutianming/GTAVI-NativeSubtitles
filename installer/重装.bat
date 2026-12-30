@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem Update or repair the existing install from THIS package (offline).
rem For an online update download use Update.bat instead. config.ini is kept.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" -Action Update %*
exit /b %errorlevel%
