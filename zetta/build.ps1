# Build script for TPCH Query 5
# Run this in PowerShell from the zetta directory

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Building TPCH Query 5 Project" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

# Check if CMake is available
$cmakeCheck = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmakeCheck) {
    $cmakeVersion = cmake --version 2>&1 | Select-Object -First 1
    Write-Host "CMake found: $cmakeVersion" -ForegroundColor Green
} else {
    Write-Host "ERROR: CMake not found!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Please install CMake:" -ForegroundColor Yellow
    Write-Host "  1. Download from: https://cmake.org/download/" -ForegroundColor Gray
    Write-Host "  2. Or use Chocolatey: choco install cmake" -ForegroundColor Gray
    Write-Host ""
    exit 1
}

Write-Host ""

# Create build directory
if (Test-Path "build") {
    Write-Host "Removing old build directory..." -ForegroundColor Yellow
    Remove-Item "build" -Recurse -Force
}

Write-Host "Creating build directory..." -ForegroundColor Cyan
New-Item -ItemType Directory -Path "build" | Out-Null
Set-Location "build"

Write-Host "Running CMake..." -ForegroundColor Cyan
cmake ..

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "CMake configuration failed!" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Write-Host ""
Write-Host "Compiling project..." -ForegroundColor Cyan

# Check if we're on Windows (use cmake --build) or have make
if (Get-Command cmake -ErrorAction SilentlyContinue) {
    cmake --build . --config Release
} elseif (Get-Command make -ErrorAction SilentlyContinue) {
    make
} else {
    Write-Host "No build tool found (make or cmake --build)" -ForegroundColor Red
    Write-Host "Please install a build tool" -ForegroundColor Yellow
    Set-Location ..
    exit 1
}

$buildResult = $LASTEXITCODE
Set-Location ..

Write-Host ""

# Check for executable in common locations (Visual Studio puts it in Release/Debug)
$exePath = $null
if (Test-Path "build\Release\tpch_query5.exe") {
    $exePath = "build\Release\tpch_query5.exe"
} elseif (Test-Path "build\Debug\tpch_query5.exe") {
    $exePath = "build\Debug\tpch_query5.exe"
} elseif (Test-Path "build\tpch_query5.exe") {
    $exePath = "build\tpch_query5.exe"
}

if ($buildResult -eq 0 -and $exePath) {
    Write-Host "==========================================" -ForegroundColor Green
    Write-Host "BUILD SUCCESSFUL!" -ForegroundColor Green
    Write-Host "==========================================" -ForegroundColor Green
    Write-Host ""
    $exe = Get-Item $exePath
    Write-Host "Executable: $($exe.FullName)" -ForegroundColor Gray
    Write-Host "Size: $([math]::Round($exe.Length/1KB, 2)) KB" -ForegroundColor Gray
    Write-Host ""
    Write-Host "Next steps:" -ForegroundColor Yellow
    Write-Host "  1. Run: .\run_query_1thread.ps1" -ForegroundColor White
    Write-Host "  2. Run: .\run_query_4threads.ps1" -ForegroundColor White
} else {
    Write-Host "==========================================" -ForegroundColor Red
    Write-Host "BUILD FAILED" -ForegroundColor Red
    Write-Host "==========================================" -ForegroundColor Red
    Write-Host ""
    Write-Host "Check the error messages above." -ForegroundColor Yellow
    exit 1
}

