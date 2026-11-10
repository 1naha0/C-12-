@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo ====== 开始编译 ======
set SRC="Source Files\main.cpp" "Source Files\DataManager.cpp" "Source Files\AuthManager.cpp" "Source Files\ScoreService.cpp" "Source Files\Logger.cpp" "Source Files\Report.cpp" "Source Files\Menu.cpp"
g++ -g -std=c++17 -I "Header Files" %SRC% -o a.exe
if %errorlevel% equ 0 (
    echo 编译成功，正在运行...
    echo ----------------------
    a.exe
) else (
    echo 编译出错，请看上面的报错信息
)
pause
