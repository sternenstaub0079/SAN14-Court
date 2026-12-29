@echo off
setlocal
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Court.ps1" -Action Install
set "result=%errorlevel%"
if /I not "%~1"=="quiet" pause
exit /b %result%
