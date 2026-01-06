# Build and Run script for LVGL GUI project
# This script builds the project and runs it if build succeeds

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  LVGL GUI - Build and Run" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Get the script directory
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Run build script
Write-Host "[1/2] Building project..." -ForegroundColor Yellow
& "$ScriptDir\build.ps1"

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "[2/2] Running application..." -ForegroundColor Yellow
    Write-Host ""
    
    # Run the application
    & "$ScriptDir\run.ps1"
} else {
    Write-Host ""
    Write-Host "Build failed. Skipping run." -ForegroundColor Red
    exit 1
}
