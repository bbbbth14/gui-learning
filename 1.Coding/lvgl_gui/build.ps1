# Build script for LVGL GUI project
# This script uses MSYS2 MinGW64 environment to build the project

Write-Host "Building LVGL GUI project..." -ForegroundColor Green

# Get the script directory
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ScriptDir "build"

# Create build directory if it doesn't exist
if (-not (Test-Path $BuildDir)) {
    Write-Host "Creating build directory..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

# Convert Windows path to Unix path for MSYS2
$UnixPath = $ScriptDir -replace '\\', '/' -replace '^([A-Z]):', '/$(($matches[0][0]).ToLower())'
$UnixPath = $UnixPath.Substring(0,1).ToLower() + $UnixPath.Substring(1)

# Run CMake and Ninja in MSYS2 environment
Write-Host "Running CMake and Ninja..." -ForegroundColor Cyan
& C:\msys64\msys2_shell.cmd -mingw64 -defterm -no-start -here -c "cd /c/BienTH/00.Learning/17.LVGL/1.Coding/lvgl_gui/build && cmake -G Ninja .. && ninja"

if ($LASTEXITCODE -eq 0) {
    Write-Host "`nBuild successful!" -ForegroundColor Green
    Write-Host "Executable: $BuildDir\lvgl_demo.exe" -ForegroundColor White
    Write-Host "`nTo run: .\run.ps1" -ForegroundColor Yellow
} else {
    Write-Host "`nBuild failed!" -ForegroundColor Red
    exit 1
}
