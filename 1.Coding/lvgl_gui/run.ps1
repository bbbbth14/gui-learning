# Run script for LVGL GUI project
# This script runs the executable in MSYS2 environment with proper library paths

Write-Host "Running LVGL GUI..." -ForegroundColor Green

# Get the script directory
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ScriptDir "build"
$ExePath = Join-Path $BuildDir "lvgl_demo.exe"

# Check if executable exists
if (-not (Test-Path $ExePath)) {
    Write-Host "Error: lvgl_demo.exe not found!" -ForegroundColor Red
    Write-Host "Please run .\build.ps1 first" -ForegroundColor Yellow
    exit 1
}

# Run the application in MSYS2 environment
& C:\msys64\msys2_shell.cmd -mingw64 -defterm -no-start -here -c "cd /c/BienTH/00.Learning/17.LVGL/1.Coding/lvgl_gui/build && ./lvgl_demo.exe"

if ($LASTEXITCODE -ne 0) {
    Write-Host "`nApplication exited with error code: $LASTEXITCODE" -ForegroundColor Red
}
