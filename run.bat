@echo off
REM Build (incremental) and launch Pac-Man.
setlocal
call "%~dp0build.bat"
if errorlevel 1 exit /b %ERRORLEVEL%
cd /d "%~dp0"
pacman.exe
