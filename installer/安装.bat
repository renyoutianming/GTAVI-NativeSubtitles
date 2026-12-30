@echo off
chcp 65001 >nul
setlocal
title GtaNativeSub
rem ?? / ?? / ?????Install.bat ?????????
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" %*
exit /b %errorlevel%
