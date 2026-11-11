@echo off
setlocal
cd /d "%~dp0"

set "QTDIR=D:\Qt\6.5.3\mingw_64"
set "MINGWDIR=D:\Qt\Tools\mingw1120_64"
set "PATH=%QTDIR%\bin;%MINGWDIR%\bin;%PATH%"

echo ====== Checking Qt toolchain ======
where qmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] qmake not found. Edit QTDIR in this script: %QTDIR%
    pause
    exit /b 1
)
echo Qt    : %QTDIR%
echo MinGW : %MINGWDIR%

if not exist build mkdir build
pushd build

echo ====== qmake ======
qmake ..\qt.pro
if errorlevel 1 (
    echo [ERROR] qmake failed
    popd
    pause
    exit /b 1
)

echo ====== make ======
mingw32-make -j4
if errorlevel 1 (
    echo [ERROR] build failed
    popd
    pause
    exit /b 1
)

popd
echo.
echo ====== BUILD OK ======
echo Output: %~dp0build\release\ScoreManagerQt.exe
echo.
echo Run it from the repository root:
echo     cd /d C:\Users\yansh\Documents\GitHub\C-12-
echo     qt\build\release\ScoreManagerQt.exe
echo.
pause
