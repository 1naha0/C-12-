@echo off
chcp 65001 >nul
cd /d "%~dp0"

set QTDIR=D:\Qt\6.5.3\mingw_64
set MINGWDIR=D:\Qt\Tools\mingw1120_64
set PATH=%QTDIR%\bin;%MINGWDIR%\bin;%PATH%

echo ====== 检查环境 ======
where qmake >nul 2>nul || (echo 找不到 qmake，请修改脚本里的 QTDIR & pause & exit /b 1)

if not exist build mkdir build
cd build

echo ====== qmake ======
qmake ..\qt.pro
if errorlevel 1 (echo qmake 失败 & pause & exit /b 1)

echo ====== 编译 ======
mingw32-make -j4
if errorlevel 1 (echo 编译失败 & pause & exit /b 1)

echo.
echo ====== 编译成功 ======
echo 程序位置: %~dp0build\release\ScoreManagerQt.exe
echo 运行前请把工作目录切到仓库根目录（否则读不到 users.txt）
echo.
pause
