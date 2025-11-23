# PowerShell script to build and test in Docker

$projectPath = "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Rover Visualizer - Docker Build & Test" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

# Check Docker
Write-Host "Checking Docker..." -ForegroundColor Yellow
try {
    docker ps | Out-Null
    Write-Host "✓ Docker is running" -ForegroundColor Green
} catch {
    Write-Host "✗ Docker is not running. Please start Docker Desktop." -ForegroundColor Red
    exit 1
}

# Build image
Write-Host ""
Write-Host "Building Docker image (this may take a few minutes)..." -ForegroundColor Yellow
Set-Location $projectPath
docker build -t rover-visualizer .

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Docker build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "✓ Docker image built successfully" -ForegroundColor Green

# Instructions
Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Next Steps:" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "1. Run container:" -ForegroundColor Yellow
Write-Host "   docker run -it --rm -v `"${PWD}:/workspace`" -w /workspace --network host rover-visualizer" -ForegroundColor White
Write-Host ""
Write-Host "2. Inside container:" -ForegroundColor Yellow
Write-Host "   cd build" -ForegroundColor White
Write-Host "   make extract" -ForegroundColor White
Write-Host "   make" -ForegroundColor White
Write-Host "   make run  # In one terminal" -ForegroundColor White
Write-Host "   ./bin/RoverVisualizer  # In another terminal" -ForegroundColor White
Write-Host ""

