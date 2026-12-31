@echo off
setlocal
set "MGR=%~dp0manager.ps1"
if not exist "%MGR%" set "MGR=%~dp0installer\manager.ps1"
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%MGR%" %*
exit /b %errorlevel%
