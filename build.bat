@echo off
REM Build the Pac-Man project with the bundled w64devkit toolchain.
REM Forwards any extra args to make, e.g.   build.bat clean

setlocal
cd /d "%~dp0"
set "PATH=%~dp0tools\w64devkit\bin;%PATH%"

if not exist "%~dp0tools\w64devkit\bin\g++.exe" (
    echo [build] Toolchain not found at tools\w64devkit\.
    echo [build] Run setup.ps1 first ^(right-click ^> Run with PowerShell^),
    echo [build] or in VS Code run the "setup toolchain" task.
    exit /b 1
)
if not exist "%~dp0tools\raylib\include\raylib.h" (
    echo [build] raylib not found at tools\raylib\.
    echo [build] Run setup.ps1 first to download it.
    exit /b 1
)

mingw32-make %*
exit /b %ERRORLEVEL%
