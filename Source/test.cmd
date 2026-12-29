@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0"
set flags=/nologo /EHsc /utf-8 /std:c++17 /O2 /MT /W3 /DUNICODE /D_UNICODE
ml64 /nologo /c /DCOURT_FIXTURE /FoHanAbsenceTest.obj HanAbsence.asm || exit /b 1
cl %flags% TestHost.cpp HanAbsenceTest.obj /Fe:TestHost.exe /link /MANIFEST:EMBED /MANIFESTINPUT:compat.manifest || exit /b 1
TestHost.exe
