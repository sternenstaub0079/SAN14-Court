@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0"
cl /nologo /EHsc /utf-8 /std:c++17 /O2 /MT /W3 /DUNICODE /D_UNICODE DisplayTest.cpp /Fe:DisplayTest.exe || exit /b 1
DisplayTest.exe %*
