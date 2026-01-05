# Run TPCH Query 5 with 4 threads
# Make sure you've built the project first (run build.ps1)

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Running TPCH Query 5 (4 Threads)" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

# Check if executable exists (check common locations)
$exePath = $null
if (Test-Path "build\Release\tpch_query5.exe") {
    $exePath = "build\Release\tpch_query5.exe"
} elseif (Test-Path "build\Debug\tpch_query5.exe") {
    $exePath = "build\Debug\tpch_query5.exe"
} elseif (Test-Path "build\tpch_query5.exe") {
    $exePath = "build\tpch_query5.exe"
}

if (-not $exePath) {
    Write-Host "ERROR: tpch_query5.exe not found!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Please build the project first:" -ForegroundColor Yellow
    Write-Host "  .\build.ps1" -ForegroundColor White
    Write-Host ""
    exit 1
}

# Set paths
$tablePath = "..\tpch-dbgen"
$resultPath = "results_4threads.txt"

# Check if data files exist
$requiredFiles = @("customer.tbl", "orders.tbl", "lineitem.tbl", "supplier.tbl", "nation.tbl", "region.tbl")
$missingFiles = @()

foreach ($file in $requiredFiles) {
    if (-not (Test-Path "$tablePath\$file")) {
        $missingFiles += $file
    }
}

if ($missingFiles.Count -gt 0) {
    Write-Host "ERROR: Missing data files:" -ForegroundColor Red
    foreach ($file in $missingFiles) {
        Write-Host "  - $file" -ForegroundColor Yellow
    }
    Write-Host ""
    Write-Host "Please generate the data first:" -ForegroundColor Yellow
    Write-Host "  cd ..\tpch-dbgen" -ForegroundColor White
    Write-Host "  .\dbgen.exe -s 2" -ForegroundColor White
    Write-Host ""
    exit 1
}

Write-Host "Configuration:" -ForegroundColor Cyan
Write-Host "  Region: ASIA" -ForegroundColor Gray
Write-Host "  Start Date: 1994-01-01" -ForegroundColor Gray
Write-Host "  End Date: 1995-01-01" -ForegroundColor Gray
Write-Host "  Threads: 4" -ForegroundColor Gray
Write-Host "  Table Path: $tablePath" -ForegroundColor Gray
Write-Host "  Result Path: $resultPath" -ForegroundColor Gray
Write-Host ""

# Measure execution time
$startTime = Get-Date

Write-Host "Executing query..." -ForegroundColor Cyan
Write-Host ""

& $exePath `
    --r_name "ASIA" `
    --start_date "1994-01-01" `
    --end_date "1995-01-01" `
    --threads 4 `
    --table_path $tablePath `
    --result_path $resultPath

$endTime = Get-Date
$duration = $endTime - $startTime

Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan

if ($LASTEXITCODE -eq 0 -and (Test-Path $resultPath)) {
    Write-Host "QUERY EXECUTED SUCCESSFULLY!" -ForegroundColor Green
    Write-Host "==========================================" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "Execution Time: $($duration.TotalSeconds) seconds" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Results saved to: $resultPath" -ForegroundColor Green
    Write-Host ""
    Write-Host "Results:" -ForegroundColor Cyan
    Write-Host "----------------------------------------" -ForegroundColor Gray
    Get-Content $resultPath
    Write-Host "----------------------------------------" -ForegroundColor Gray
} else {
    Write-Host "QUERY EXECUTION FAILED" -ForegroundColor Red
    Write-Host "==========================================" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "Check the error messages above." -ForegroundColor Yellow
    exit 1
}

