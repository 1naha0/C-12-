@echo off
setlocal
rem Switch to repo root so users.txt / scores.txt can be found
cd /d "%~dp0.."
set "PATH=D:\Qt\6.5.3\mingw_64\bin;%PATH%"

if not exist "qt\build\release\ScoreManagerQt.exe" (
    echo [ERROR] ScoreManagerQt.exe not found. Run qt\build.bat first.
    pause
    exit /b 1
)

start "" "qt\build\release\ScoreManagerQt.exe"
