@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0"
set flags=/nologo /EHsc /utf-8 /std:c++17 /O2 /MT /W3 /DUNICODE /D_UNICODE
rc /nologo /fo Faces.res Faces.rc || exit /b 1
cl %flags% /DPREVIEW View.cpp Faces.res /Fe:Preview.exe /link /subsystem:windows || exit /b 1
Preview.exe --verify || exit /b 1
if not exist Bridge.h exit /b 0
ml64 /nologo /c /FoHanAbsence.obj HanAbsence.asm || exit /b 1
cl %flags% /LD View.cpp Faces.res HanAbsence.obj /Fe:SAN14_CourtView.dll /link /implib:ui.lib /Brepro || exit /b 1
dumpbin /nologo /exports SAN14_CourtView.dll | findstr SAN14_ModInitV1
popd
