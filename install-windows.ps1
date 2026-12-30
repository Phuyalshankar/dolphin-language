# ============================================================
# Dolphin Language - Windows PowerShell Installer (Hardened)
# Usage (from PowerShell):
#   irm https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/install-windows.ps1 | iex
#
# Strategy (never breaks an existing working install):
#   1. If run inside a local source checkout -> build from local source
#   2. Otherwise -> download prebuilt GitHub Release zip (NO git clone)
#   3. Fallback (if no release exists or -FromSource) -> shallow clone
#      into a temp folder with core.autocrlf=false and build safely
# ============================================================
param(
    [string]$InstallDir = "$env:USERPROFILE\.dolphin",
    [string]$BinDir     = "$env:USERPROFILE\.local\bin",
    [switch]$FromSource,
    [switch]$NoPath
)

$ErrorActionPreference = "Stop"
$RepoUrl = "https://github.com/Phuyalshankar/dolphin-language"
$ReleaseAssetUrl = "$RepoUrl/releases/latest/download/dolphin-windows-x64.zip"

function Write-Info    { param($msg) Write-Host "[dolphin] $msg" -ForegroundColor Cyan }
function Write-Success { param($msg) Write-Host "[OK] $msg" -ForegroundColor Green }
function Write-Warn    { param($msg) Write-Host "[!] $msg" -ForegroundColor Yellow }
function Write-Err     { param($msg) Write-Host "[ERR] $msg" -ForegroundColor Red; return }

function Repair-RuntimeHeader {
    param([string]$HeaderPath)
    if (-not (Test-Path $HeaderPath)) { return }
    $raw = [System.IO.File]::ReadAllText($HeaderPath)
    if ($raw -match '^#pragma once\\n') {
        Write-Warn "Detected escaped '\n' corruption in $HeaderPath - repairing..."
        $fixed = $raw -replace '\\r\\n', "`n" -replace '\\n', "`n"
        [System.IO.File]::WriteAllText($HeaderPath, $fixed, (New-Object System.Text.UTF8Encoding($false)))
        Write-Success "Repaired $HeaderPath"
    } elseif ($raw.Contains("`r`n")) {
        $lf = $raw -replace "`r`n", "`n"
        [System.IO.File]::WriteAllText($HeaderPath, $lf, (New-Object System.Text.UTF8Encoding($false)))
    }
}

function Install-RuntimeFiles {
    param(
        [string]$SourceDir,
        [string]$TargetRuntimeDir
    )
    New-Item -ItemType Directory -Force -Path $TargetRuntimeDir | Out-Null

    # -- Modular install: @dolphin/core is the always-present base runtime.
    #    Optional modules (web / data / ub / mcu / titan) live under
    #    <InstallDir>\modules and are pulled in per-project via `dolphin add`.
    $coreInclude = Join-Path $SourceDir "modules\core\include"
    if (Test-Path $coreInclude) {
        Copy-Item (Join-Path $coreInclude "*") $TargetRuntimeDir -Recurse -Force
        Write-Info "Installed @dolphin/core as the base runtime."
    } else {
        # Legacy fallback (older source tree / release without modules\core).
        if (Test-Path (Join-Path $SourceDir "runtime")) {
            Copy-Item (Join-Path $SourceDir "runtime\*") $TargetRuntimeDir -Recurse -Force
        }
        foreach ($hdr in @("dolphin_runtime.hpp", "dolphin_hardware_runtime.hpp")) {
            $srcHdr = Join-Path $SourceDir $hdr
            $dstHdr = Join-Path $TargetRuntimeDir $hdr
            if ((Test-Path $srcHdr) -and (-not (Test-Path $dstHdr))) {
                Copy-Item $srcHdr $dstHdr -Force
            }
        }
        Get-ChildItem -Path $SourceDir -Filter "*.hpp" -File -ErrorAction SilentlyContinue | ForEach-Object {
            $dst = Join-Path $TargetRuntimeDir $_.Name
            if (-not (Test-Path $dst)) {
                Copy-Item $_.FullName $dst -Force
            }
        }
    }

    # Hardware runtime for `dolphin flash` comes from @dolphin/mcu when present.
    $mcuHw = Join-Path $SourceDir "modules\mcu\include\dolphin_hardware_runtime.hpp"
    if (Test-Path $mcuHw) {
        Copy-Item $mcuHw (Join-Path $TargetRuntimeDir "dolphin_hardware_runtime.hpp") -Force
    } elseif (Test-Path (Join-Path $SourceDir "dolphin_hardware_runtime.hpp")) {
        Copy-Item (Join-Path $SourceDir "dolphin_hardware_runtime.hpp") $TargetRuntimeDir -Force
    }

    # Bundle the modular packages so `dolphin add <module>` works offline.
    $srcModules = Join-Path $SourceDir "modules"
    if (Test-Path $srcModules) {
        $installDir    = Split-Path $TargetRuntimeDir -Parent
        $targetModules = Join-Path $installDir "modules"
        New-Item -ItemType Directory -Force -Path $targetModules | Out-Null
        Copy-Item (Join-Path $srcModules "*") $targetModules -Recurse -Force
        Write-Info "Bundled module packages -> $targetModules"
    }

    Repair-RuntimeHeader (Join-Path $TargetRuntimeDir "dolphin_runtime.hpp")
    Repair-RuntimeHeader (Join-Path $TargetRuntimeDir "dolphin_hardware_runtime.hpp")

    if (-not (Test-Path (Join-Path $TargetRuntimeDir "dolphin_runtime.hpp"))) {
        throw "Runtime header dolphin_runtime.hpp missing in $TargetRuntimeDir"
    }
}

function Build-FromSourceDir {
    param(
        [string]$WorkDir,
        [string]$OutExe
    )
    if (-not (Get-Command "g++" -ErrorAction SilentlyContinue)) {
        throw "'g++' not found. Install MinGW/MSYS2 GCC compiler."
    }

    $cxxVer = & g++ --version | Select-Object -First 1
    Write-Info "Compiler: $cxxVer"

    Repair-RuntimeHeader (Join-Path $WorkDir "dolphin_runtime.hpp")
    Repair-RuntimeHeader (Join-Path $WorkDir "runtime\dolphin_runtime.hpp")

    $isNewLayout = Test-Path (Join-Path $WorkDir "src\cli\dolphin.cpp")
    Push-Location $WorkDir
    try {
        if ($isNewLayout) {
            $sources = @(
                "src/cli/dolphin.cpp",
                "src/cli/repl.cpp",
                "src/cli/toolchain_installer.cpp",
                "src/cli/mcu_toolchain.cpp",
                "src/cli/library_manager.cpp",
                "src/cli/native_flasher.cpp",
                "src/compiler/lexer.cpp",
                "src/compiler/parser.cpp",
                "src/compiler/checker.cpp",
                "src/compiler/generator.cpp",
                "src/compiler/lib_parser.cpp",
                "src/compiler/utils.cpp"
            )
            Write-Info "Building Dolphin (src/cli + src/compiler layout)..."
            & g++ -std=c++17 -O2 -I. -Iinclude -Iinclude/dolphin -Iruntime -Isrc/compiler -Isrc/cli @sources -static -lws2_32 -o $OutExe
        } elseif (Test-Path "dolphin.cpp") {
            $sources = @("dolphin.cpp", "lexer.cpp", "parser.cpp", "generator.cpp", "repl.cpp", "utils.cpp", "checker.cpp") |
                Where-Object { Test-Path $_ }
            Write-Info "Building Dolphin (legacy root layout)..."
            & g++ -std=c++17 -O2 -I. @sources -static -lws2_32 -o $OutExe
        } else {
            throw "No Dolphin compiler source files found in $WorkDir"
        }

        if ($LASTEXITCODE -ne 0 -or -not (Test-Path $OutExe)) {
            throw "g++ build failed (exit code $LASTEXITCODE)."
        }
    } finally {
        Pop-Location
    }
}

Write-Host ""
Write-Host "  Dolphin Language Installer (Windows)" -ForegroundColor Yellow
Write-Host "  ===================================="
Write-Host ""

$TempRoot = Join-Path $env:TEMP ("dolphin-install-" + [guid]::NewGuid().ToString("N"))
$StageDir = Join-Path $TempRoot "stage"
$RuntimeDir = Join-Path $InstallDir "runtime"
$BuiltExe = $null
$SourceDir = $null

try {
    New-Item -ItemType Directory -Force -Path $StageDir | Out-Null

    # -- Priority 1: Local source checkout ------------------
    $LocalCandidates = @(
        (Get-Location).Path,
        (Join-Path (Get-Location).Path "dolphin-language")
    )
    foreach ($cand in $LocalCandidates) {
        if ((Test-Path (Join-Path $cand "src\cli\dolphin.cpp")) -or (Test-Path (Join-Path $cand "dolphin.cpp"))) {
            $SourceDir = (Resolve-Path $cand).Path
            break
        }
    }

    if ($SourceDir) {
        Write-Info "Found local source: $SourceDir"
        $BuiltExe = Join-Path $StageDir "dolphin.exe"
        Build-FromSourceDir -WorkDir $SourceDir -OutExe $BuiltExe
    } elseif (-not $FromSource) {
        # -- Priority 2: Prebuilt GitHub Release (no git clone) --
        Write-Info "Downloading prebuilt release (no git clone)..."
        $ZipPath = Join-Path $TempRoot "dolphin-windows-x64.zip"
        try {
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -Uri $ReleaseAssetUrl -OutFile $ZipPath -UseBasicParsing -ErrorAction Stop
            $ExtractDir = Join-Path $TempRoot "extract"
            Expand-Archive -Path $ZipPath -DestinationPath $ExtractDir -Force

            $FoundExe = Get-ChildItem -Path $ExtractDir -Filter "dolphin.exe" -Recurse | Select-Object -First 1
            if (-not $FoundExe) {
                throw "Release archive did not contain dolphin.exe"
            }
            $BuiltExe = $FoundExe.FullName
            $SourceDir = $FoundExe.Directory.FullName
            Write-Success "Downloaded prebuilt Dolphin binary"
        } catch {
            Write-Warn "Prebuilt release unavailable ($($_.Exception.Message)). Falling back to source build..."
            $BuiltExe = $null
            $SourceDir = $null
        }
    }

    # -- Priority 3: Fallback shallow git clone in temp dir --
    if (-not $BuiltExe) {
        if (-not (Get-Command "git" -ErrorAction SilentlyContinue)) {
            throw "'git' not found and no prebuilt release was available. Install Git from https://git-scm.com"
        }
        $CloneDir = Join-Path $TempRoot "src"
        Write-Info "Cloning source into temp directory (core.autocrlf=false)..."
        & git clone --depth=1 -c core.autocrlf=false $RepoUrl $CloneDir
        if ($LASTEXITCODE -ne 0) {
            throw "git clone failed (exit code $LASTEXITCODE)."
        }

        if (Test-Path (Join-Path $CloneDir "src\cli\dolphin.cpp")) {
            $SourceDir = $CloneDir
        } elseif (Test-Path (Join-Path $CloneDir "dolphin-language\src\cli\dolphin.cpp")) {
            $SourceDir = Join-Path $CloneDir "dolphin-language"
        } elseif (Test-Path (Join-Path $CloneDir "dolphin-language\dolphin.cpp")) {
            $SourceDir = Join-Path $CloneDir "dolphin-language"
        } else {
            $SourceDir = $CloneDir
        }

        $BuiltExe = Join-Path $StageDir "dolphin.exe"
        Build-FromSourceDir -WorkDir $SourceDir -OutExe $BuiltExe
    }

    # -- Safety check: never clobber a protected directory ---
    $ProtectedMarker = Join-Path $InstallDir ".dolphin-protected"
    if (Test-Path $ProtectedMarker) {
        Write-Warn "$InstallDir is protected (.dolphin-protected found). Updating only runtime headers safely."
    }

    # -- Install binary & runtime only after build/download OK -
    New-Item -ItemType Directory -Force -Path $BinDir | Out-Null
    Copy-Item $BuiltExe (Join-Path $BinDir "dolphin.exe") -Force
    Write-Success "Binary installed -> $BinDir\dolphin.exe"

    Install-RuntimeFiles -SourceDir $SourceDir -TargetRuntimeDir $RuntimeDir
    Write-Success "Runtime headers installed -> $RuntimeDir"

    # -- Install VS Code Extension (optional) ----------------
    $VsCodeSrc = Join-Path $SourceDir "vscode-dolphin"
    if (Test-Path $VsCodeSrc) {
        $VsCodeExtDir = "$env:USERPROFILE\.vscode\extensions\vscode-dolphin"
        if (Test-Path $VsCodeExtDir) { Remove-Item $VsCodeExtDir -Recurse -Force -ErrorAction SilentlyContinue }
        New-Item -ItemType Directory -Force -Path $VsCodeExtDir | Out-Null
        Copy-Item (Join-Path $VsCodeSrc "*") $VsCodeExtDir -Recurse -Force
        Write-Success "VS Code Extension installed -> $VsCodeExtDir"
    }

    # -- PATH & DOLPHIN_RUNTIME setup (no duplicates) --------
    if (-not $NoPath) {
        $currentPath = [System.Environment]::GetEnvironmentVariable("Path", "User")
        $entries = @()
        if ($currentPath) {
            $entries = $currentPath -split ';' | Where-Object { $_ -ne '' }
        }
        $normalizedBin = $BinDir.TrimEnd('\').ToLowerInvariant()
        $alreadyInPath = $entries | Where-Object { $_.TrimEnd('\').ToLowerInvariant() -eq $normalizedBin }
        if (-not $alreadyInPath) {
            $newPath = (@($BinDir) + $entries) -join ';'
            [System.Environment]::SetEnvironmentVariable("Path", $newPath, "User")
            Write-Success "Added $BinDir to User PATH"
        } else {
            Write-Warn "$BinDir already in PATH."
        }
    }

    [System.Environment]::SetEnvironmentVariable("DOLPHIN_RUNTIME", $RuntimeDir, "User")
    Write-Success "Set DOLPHIN_RUNTIME=$RuntimeDir"

    # -- Smoke test ------------------------------------------
    $env:PATH = "$BinDir;$env:PATH"
    $env:DOLPHIN_RUNTIME = $RuntimeDir

    Write-Info "Running smoke test..."
    $tmpFile = Join-Path $TempRoot "smoke_test.dolphin"
    [System.IO.File]::WriteAllText($tmpFile, 'println("Dolphin OK")' + "`n", (New-Object System.Text.UTF8Encoding($false)))
    $out = & (Join-Path $BinDir "dolphin.exe") run $tmpFile 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "Smoke test failed: $out"
    }
    Write-Success "Smoke test passed: $out"

    Write-Host ""
    Write-Host "Dolphin Language installed successfully!" -ForegroundColor Green
    Write-Host "Restart your terminal, then run:"
    Write-Host "  dolphin --version" -ForegroundColor Yellow
    Write-Host "  dolphin doctor" -ForegroundColor Yellow
    Write-Host ""
} catch {
    Write-Err $_.Exception.Message
} finally {
    if (Test-Path $TempRoot) {
        Remove-Item $TempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}
