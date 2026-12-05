@echo off
echo Building Dolphin Compiler...
g++ -std=c++17 -O2 dolphin.cpp lexer.cpp parser.cpp generator.cpp repl.cpp utils.cpp checker.cpp lib_parser.cpp toolchain_installer.cpp -static -lws2_32 -o dolphin.exe
if %ERRORLEVEL% EQU 0 (
    if exist "%USERPROFILE%\.dolphin\runtime_headers" (
        xcopy /E /Y /Q runtime "%USERPROFILE%\.dolphin\runtime_headers\runtime" > nul 2>&1
        copy /Y *.hpp "%USERPROFILE%\.dolphin\runtime_headers\" > nul 2>&1
    )
    echo.
    echo ✓ Build successful! dolphin.exe is ready
    dolphin.exe --version
) else (
    echo.
    echo ✗ Build failed!
    exit /b 1
)
