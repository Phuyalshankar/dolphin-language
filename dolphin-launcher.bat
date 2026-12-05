@echo off
chcp 65001 > nul
color 0B
cls

echo.
echo    ╔═══════════════════════════════════════════╗
echo    ║     🐬 Dolphin Language Launcher         ║
echo    ╚═══════════════════════════════════════════╝
echo.
echo    [1] चलाउनुहोस् Demo Program
echo    [2] Interactive REPL खोल्नुहोस्
echo    [3] आफ्नो Program चलाउनुहोस्
echo    [4] बिग्रेको Fix गर्नुहोस्
echo    [5] Version हेर्नुहोस्
echo    [6] Guide खोल्नुहोस्
echo    [0] बन्द गर्नुहोस्
echo.
echo    ═══════════════════════════════════════════
echo.

set /p choice="   तपाईंको Choice (0-6): "

if "%choice%"=="1" goto demo
if "%choice%"=="2" goto repl
if "%choice%"=="3" goto custom
if "%choice%"=="4" goto fix
if "%choice%"=="5" goto version
if "%choice%"=="6" goto guide
if "%choice%"=="0" exit
goto menu

:demo
cls
echo Demo चलाइरहेको छ...
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
d:\dolphin-cpp\dolphin.exe run demo_app.dolphin
pause
goto menu

:repl
cls
echo Interactive REPL सुरु भइरहेको छ...
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
d:\dolphin-cpp\dolphin.exe repl
pause
goto menu

:custom
cls
echo.
set /p filename="   File name (.dolphin): "
if "%filename%"=="" goto custom
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
d:\dolphin-cpp\dolphin.exe run %filename%
pause
goto menu

:fix
cls
echo Fix गरिरहेको छ...
powershell -ExecutionPolicy Bypass -File "d:\dolphin-cpp\fix-dolphin.ps1"
pause
goto menu

:version
cls
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
d:\dolphin-cpp\dolphin.exe --version
echo.
pause
goto menu

:guide
start quick-guide.html
goto menu

:menu
cls
goto :eof
