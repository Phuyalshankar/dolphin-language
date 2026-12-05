# Dolphin Language Auto-Fix Script
# Run this if dolphin stops working after git pull

$ErrorActionPreference = "Stop"

Write-Host "Dolphin Language Auto-Fix" -ForegroundColor Cyan
Write-Host ("=" * 50)

# Check if runtime header is corrupted
$runtimeHeader = "d:\dolphin-cpp\runtime\dolphin_runtime.hpp"
if (Test-Path $runtimeHeader) {
    $content = Get-Content $runtimeHeader -Raw
    if ($content -match '\\n') {
        Write-Host "Detected corrupted runtime header" -ForegroundColor Red
        Write-Host "Fixing..." -ForegroundColor Yellow

        $fixed = "#pragma once`n#include `"full.hpp`"`n#include `"ub.hpp`"`n"
        Set-Content $runtimeHeader $fixed
        Write-Host "Fixed runtime/dolphin_runtime.hpp" -ForegroundColor Green
    } else {
        Write-Host "Runtime header is OK" -ForegroundColor Green
    }
}

# Check root header
$rootHeader = "d:\dolphin-cpp\dolphin_runtime.hpp"
if (Test-Path $rootHeader) {
    $content = Get-Content $rootHeader -Raw
    if ($content -match '\\n' -or $content -match '__has_include') {
        Write-Host "Detected corrupted root header" -ForegroundColor Red
        Write-Host "Fixing..." -ForegroundColor Yellow

        $fixed = "#pragma once`n#include `"runtime/full.hpp`"`n#include `"runtime/ub.hpp`"`n"
        Set-Content $rootHeader $fixed
        Write-Host "Fixed dolphin_runtime.hpp" -ForegroundColor Green
    } else {
        Write-Host "Root header is OK" -ForegroundColor Green
    }
}

# Test dolphin.exe
Write-Host ""
Write-Host "Testing dolphin.exe..." -ForegroundColor Cyan
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
$testOutput = & "d:\dolphin-cpp\dolphin.exe" --version 2>&1 | Out-String
if ($LASTEXITCODE -eq 0) {
    Write-Host "Dolphin is working!" -ForegroundColor Green
    Write-Host $testOutput
} else {
    Write-Host "Dolphin still has issues" -ForegroundColor Red
}

Write-Host ""
Write-Host ("=" * 50)
Write-Host "Quick Commands:" -ForegroundColor Cyan
Write-Host "  .\dlang.ps1 run file.dolphin"
Write-Host "  .\dlang.ps1 --version"
Write-Host "  .\dlang.ps1 repl"
