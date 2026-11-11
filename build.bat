@echo off
setlocal
cd /d "%~dp0"

echo ====== Building console version ======
g++ -g -std=c++17 -I "Header Files" "Source Files\main.cpp" "Source Files\DataManager.cpp" "Source Files\AuthManager.cpp" "Source Files\ScoreService.cpp" "Source Files\Logger.cpp" "Source Files\Report.cpp" "Source Files\Menu.cpp" -o a.exe
if errorlevel 1 (
    echo [ERROR] compile failed, see messages above
    pause
    exit /b 1
)

echo ====== BUILD OK, starting program ======
echo --------------------------------------
a.exe
echo --------------------------------------
pause
