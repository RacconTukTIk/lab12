@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>&1
if errorlevel 1 (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
)
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /O2 /MT main.cpp /Fe:Lab12.exe /link user32.lib gdi32.lib opengl32.lib /SUBSYSTEM:WINDOWS
exit /b %errorlevel%
