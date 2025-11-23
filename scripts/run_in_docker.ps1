# PowerShell script to run Docker container with proper volume mount

$projectPath = "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"

Write-Host "Building Docker image..." -ForegroundColor Yellow
docker build -t rover-visualizer $projectPath

if ($LASTEXITCODE -ne 0) {
    Write-Host "Docker build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "Running Docker container..." -ForegroundColor Yellow
Write-Host "Project will be mounted at /workspace" -ForegroundColor Green

docker run -it --rm `
  -v "${projectPath}:/workspace" `
  -w /workspace `
  --network host `
  rover-visualizer

