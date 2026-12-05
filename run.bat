@echo off
if "%1"=="" (
    echo Usage: Drag and drop your .dolphin file onto this run.bat
    echo Or: run.bat yourfile.dolphin
    pause
    exit /b
)
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
d:\dolphin-cpp\dolphin.exe run %1
pause
