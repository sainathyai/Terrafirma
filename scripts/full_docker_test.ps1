# Full Docker build and test script

$ErrorActionPreference = "Stop"

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Rover Visualizer - Full Docker Test" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

# Step 1: Wait for Docker
Write-Host "Step 1: Checking Docker..." -ForegroundColor Yellow
& "$PSScriptRoot\wait_for_docker.ps1"
if ($LASTEXITCODE -ne 0) {
    Write-Host "Docker is not ready. Please start Docker Desktop and try again." -ForegroundColor Red
    exit 1
}

# Step 2: Build image
Write-Host ""
Write-Host "Step 2: Building Docker image..." -ForegroundColor Yellow
Write-Host "This may take 5-10 minutes on first run..." -ForegroundColor Gray

$projectPath = Split-Path -Parent $PSScriptRoot
Set-Location $projectPath

docker build -t rover-visualizer . 2>&1 | ForEach-Object {
    if ($_ -match "ERROR|error|Error") {
        Write-Host $_ -ForegroundColor Red
    } elseif ($_ -match "Step|RUN|COPY") {
        Write-Host $_ -ForegroundColor Cyan
    } else {
        Write-Host $_
    }
}

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "✗ Docker build failed!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "✓ Docker image built successfully!" -ForegroundColor Green

# Step 3: Instructions
Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Build Complete! Next Steps:" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "To run the container:" -ForegroundColor Yellow
Write-Host "  docker run -it --rm -v `"${PWD}:/workspace`" -w /workspace --network host rover-visualizer" -ForegroundColor White
Write-Host ""
Write-Host "Inside container, run:" -ForegroundColor Yellow
Write-Host "  cd build" -ForegroundColor White
Write-Host "  make extract" -ForegroundColor White
Write-Host "  make" -ForegroundColor White
Write-Host "  make run  # Terminal 1" -ForegroundColor White
Write-Host "  ./bin/RoverVisualizer  # Terminal 2" -ForegroundColor White
Write-Host ""

