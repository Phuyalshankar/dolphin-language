@echo off
echo ========================================
echo   DOLPHIN LANGUAGE - EMERGENCY RESTORE
echo ========================================
echo.

set BACKUP=d:\dolphin-cpp-backup-2026-12-05

if not exist "%BACKUP%" (
    echo ERROR: Backup not found at %BACKUP%
    echo Please check backup location!
    pause
    exit /b 1
)

echo Backup found at: %BACKUP%
echo.
echo WARNING: This will restore Dolphin to working state
echo Current files will be replaced!
echo.
pause

echo.
echo Restoring files...
robocopy "%BACKUP%" "d:\dolphin-cpp" /E /XD test-mcu /IS /IT

echo.
echo ========================================
echo   RESTORE COMPLETE!
echo ========================================
echo.
echo Testing...
cd /d d:\dolphin-cpp
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
dolphin.exe --version

echo.
echo Dolphin restored successfully!
pause
