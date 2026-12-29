@echo off
setlocal
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Diagnostics.ps1"
set "result=%errorlevel%"
if /I not "%~1"=="quiet" pause
exit /b %result%
