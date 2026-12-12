<#
Builds EntroTransfer for Windows and collects a redistributable folder.

Requirements (run from a "Developer PowerShell for VS" or with MinGW on PATH):
  - Qt 6.6+ for Windows (MSVC or MinGW kit)
  - CMake 3.21+ and Ninja
  - Optional: Inno Setup 6 (iscc.exe) to produce the installer

Usage:
  .\packaging\windows\build.ps1 -QtDir C:\Qt\6.8.0\msvc2022_64
#>
param(
    [Parameter(Mandatory = $true)][string]$QtDir,
    [string]$BuildDir = "build-windows",
    [string]$DistDir = "dist\EntroTransfer"
)
$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
Set-Location $root

cmake -S . -B $BuildDir -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtDir" -DENTROTRANSFER_BUILD_TESTS=OFF
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
cmake --build $BuildDir
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

if (Test-Path $DistDir) { Remove-Item -Recurse -Force $DistDir }
New-Item -ItemType Directory -Force $DistDir | Out-Null
Copy-Item (Join-Path $BuildDir "entrotransfer.exe") (Join-Path $DistDir "EntroTransfer.exe")

# Copies the Qt DLLs and plugins the executable needs.
& (Join-Path $QtDir "bin\windeployqt.exe") --release --no-translations --no-system-d3d-compiler --no-opengl-sw (Join-Path $DistDir "EntroTransfer.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

Write-Host "Portable build ready in $DistDir"

$iscc = Get-Command iscc.exe -ErrorAction SilentlyContinue
if ($iscc) {
    & $iscc.Source (Join-Path $PSScriptRoot "installer.iss")
    if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed" }
    Write-Host "Installer written to dist\"
} else {
    Write-Host "Inno Setup (iscc.exe) not found: skipped the installer."
}
