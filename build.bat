@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>nul
if errorlevel 1 (
    if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" (
        for /f "usebackq tokens=*" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
            call "%%I\Common7\Tools\VsDevCmd.bat" -arch=x64
        )
    )
)
where cl >nul 2>nul
if errorlevel 1 (
    echo Microsoft C++ compiler not found. Open Developer Command Prompt for VS.
    pause
    exit /b 1
)
cl /nologo /std:c++17 /EHsc /O2 /utf-8 main.cpp /Fe:MotionBlur.exe /link user32.lib gdi32.lib comctl32.lib
if errorlevel 1 (
    pause
    exit /b 1
)
echo Build successful: MotionBlur.exe
if /I "%~1"=="run" start "" "%~dp0MotionBlur.exe"
pause
