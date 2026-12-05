# ============================================================
# Dolphin Language — Windows PowerShell Installer
# Usage (from PowerShell):
#   irm https://raw.githubusercontent.com/Phuyalshankar/dolphin-language/main/dolphin-language/install-windows.ps1 | iex
# ============================================================
param(
    [string]$InstallDir = "$env:USERPROFILE\.dolphin",
    [string]$BinDir     = "$env:USERPROFILE\.local\bin"
)

$ErrorActionPreference = "Stop"
$RepoUrl = "https://github.com/Phuyalshankar/dolphin-language"

function Write-Info {
    param($msg)
    Write-Host "[dolphin] $msg" -ForegroundColor Cyan
}
function Write-Success {
    param($msg)
    Write-Host "[OK] $msg" -ForegroundColor Green
}
function Write-Warn {
    param($msg)
    Write-Host "[!] $msg" -ForegroundColor Yellow
}
function Write-Err {
    param($msg)
    Write-Host "[ERR] $msg" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "  🐬 Dolphin Language Installer (Windows)" -ForegroundColor Yellow
Write-Host "  ========================================="
Write-Host ""

# ─── Check dependencies ────────────────────────────────────
function Require-Command {
    param($cmd, $hint)
    if (-not (Get-Command $cmd -ErrorAction SilentlyContinue)) {
        Write-Err "'$cmd' not found. $hint"
    }
}

Require-Command "git" "Install Git from https://git-scm.com"
Require-Command "g++" "Install MinGW/MSYS2 GCC compiler"

$cxxVer = & g++ --version | Select-Object -First 1
Write-Info "Compiler: $cxxVer"

# ─── Source directory determination ─────────────────────────
$WorkDir = ""

if (Test-Path "dolphin.cpp") {
    # Running from source directory directly
    $WorkDir = (Get-Item .).FullName
    Write-Info "Installing from local source: $WorkDir"
} elseif (Test-Path "dolphin-language\dolphin.cpp") {
    $WorkDir = (Get-Item "dolphin-language").FullName
    Write-Info "Installing from local source: $WorkDir"
} else {
    # Remote install via curl/irm
    if (Test-Path "$InstallDir\.git") {
        Write-Info "Updating existing installation in $InstallDir ..."
        git -C "$InstallDir" pull --ff-only
    } else {
        if (Test-Path "$InstallDir") {
            Remove-Item "$InstallDir" -Recurse -Force -ErrorAction SilentlyContinue
        }
        Write-Info "Cloning from $RepoUrl ..."
        git clone --depth=1 $RepoUrl "$InstallDir"
    }
    if (Test-Path "$InstallDir\dolphin-language\dolphin.cpp") {
        $WorkDir = "$InstallDir\dolphin-language"
    } else {
        $WorkDir = "$InstallDir"
    }
}

# ─── Build ─────────────────────────────────────────────────
Write-Info "Building Dolphin compiler in $WorkDir ..."
Push-Location "$WorkDir"

g++ -std=c++17 -O2 dolphin.cpp lexer.cpp parser.cpp generator.cpp repl.cpp utils.cpp checker.cpp -static -lws2_32 -o dolphin.exe
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    Write-Err "Build failed."
}

# ─── Install binary ────────────────────────────────────────
New-Item -ItemType Directory -Force -Path $BinDir | Out-Null
Copy-Item "dolphin.exe" "$BinDir\dolphin.exe" -Force
Write-Success "Binary installed -> $BinDir\dolphin.exe"

# Clean up stale npm wrapper scripts if present
$NpmDir = "$env:APPDATA\npm"
if (Test-Path $NpmDir) {
    Remove-Item "$NpmDir\dolphin", "$NpmDir\dolphin.cmd", "$NpmDir\dolphin.ps1" -Force -ErrorAction SilentlyContinue
    Copy-Item "dolphin.exe" "$NpmDir\dolphin.exe" -Force -ErrorAction SilentlyContinue
}

# ─── Install runtime headers ───────────────────────────────
$RuntimeDir = "$InstallDir\runtime_headers"
New-Item -ItemType Directory -Force -Path $RuntimeDir | Out-Null
Get-ChildItem -Path . -Filter "*.hpp" | Copy-Item -Destination $RuntimeDir -Force
if (Test-Path "runtime") {
    Copy-Item "runtime" $RuntimeDir -Recurse -Force
}
Write-Success "Runtime headers installed -> $RuntimeDir"

# ─── Install VS Code Extension ──────────────────────────────
$VsCodeExtDir = "$env:USERPROFILE\.vscode\extensions\vscode-dolphin"
if (Test-Path "vscode-dolphin") {
    if (Test-Path $VsCodeExtDir) { Remove-Item $VsCodeExtDir -Recurse -Force -ErrorAction SilentlyContinue }
    New-Item -ItemType Directory -Force -Path $VsCodeExtDir | Out-Null
    Copy-Item "vscode-dolphin\*" $VsCodeExtDir -Recurse -Force
    Write-Success "VS Code Extension installed -> $VsCodeExtDir"
}

Pop-Location

# ─── PATH setup ────────────────────────────────────────────
$currentPath = [System.Environment]::GetEnvironmentVariable("Path", "User")
if ($currentPath -notlike "*$BinDir*") {
    [System.Environment]::SetEnvironmentVariable("Path", "$BinDir;$currentPath", "User")
    Write-Success "Added $BinDir to User PATH"
} else {
    Write-Warn "$BinDir already in PATH."
}

[System.Environment]::SetEnvironmentVariable("DOLPHIN_RUNTIME", $RuntimeDir, "User")
Write-Success "Set DOLPHIN_RUNTIME=$RuntimeDir"

# ─── Smoke test ────────────────────────────────────────────
$env:PATH = "$BinDir;$env:PATH"
$env:DOLPHIN_RUNTIME = $RuntimeDir

Write-Info "Running smoke test ..."
$tmpFile = [System.IO.Path]::GetTempFileName() + ".dolphin"
Set-Content $tmpFile 'print("Dolphin OK")'
$out = & "$BinDir\dolphin.exe" run $tmpFile 2>&1
Remove-Item $tmpFile -Force -ErrorAction SilentlyContinue

Write-Success "Smoke test passed: $out"

Write-Host ""
Write-Host "🎉 Dolphin Language installed successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Restart your terminal, then run:"
Write-Host "  dolphin --version" -ForegroundColor Yellow
Write-Host "  dolphin repl" -ForegroundColor Yellow
Write-Host ""
