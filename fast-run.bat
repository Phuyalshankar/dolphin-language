@echo off
REM Fast Dolphin Runner - Uses cached compilation
set DOLPHIN_RUNTIME=d:\dolphin-cpp\runtime
set DOLPHIN_CACHE=1
d:\dolphin-cpp\dolphin.exe run %1 --fast
