# Wait for Docker Desktop to be ready

Write-Host "Waiting for Docker Desktop to be ready..." -ForegroundColor Yellow

$maxAttempts = 30
$attempt = 0

while ($attempt -lt $maxAttempts) {
    try {
        $null = docker ps 2>&1
        if ($LASTEXITCODE -eq 0) {
            Write-Host "Docker is ready!" -ForegroundColor Green
            exit 0
        }
    } catch {
        # Continue waiting
    }
    
    $attempt++
    Write-Host "Attempt $attempt/$maxAttempts - Docker not ready yet..." -ForegroundColor Gray
    Start-Sleep -Seconds 2
}

Write-Host "Docker Desktop did not start in time" -ForegroundColor Red
Write-Host "Please ensure Docker Desktop is fully running" -ForegroundColor Yellow
exit 1
