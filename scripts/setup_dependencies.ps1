# Setup script for dependencies (Windows PowerShell)

Write-Host "Setting up dependencies..." -ForegroundColor Green

# Create third_party directory
New-Item -ItemType Directory -Force -Path third_party | Out-Null
Set-Location third_party

# Clone ImGui
if (-not (Test-Path "imgui")) {
    Write-Host "Cloning ImGui..." -ForegroundColor Yellow
    git clone https://github.com/ocornut/imgui.git
} else {
    Write-Host "ImGui already exists" -ForegroundColor Green
}

# Clone GLM
if (-not (Test-Path "glm")) {
    Write-Host "Cloning GLM..." -ForegroundColor Yellow
    git clone https://github.com/g-truc/glm.git
} else {
    Write-Host "GLM already exists" -ForegroundColor Green
}

# GLAD setup instructions
Write-Host ""
Write-Host "GLAD Setup Required:" -ForegroundColor Yellow
Write-Host "1. Visit https://glad.dav1d.de/"
Write-Host "2. Configure:"
Write-Host "   - Language: C/C++"
Write-Host "   - Specification: OpenGL"
Write-Host "   - API gl: Version 3.3"
Write-Host "   - Profile: Core"
Write-Host "3. Generate and download"
Write-Host "4. Extract to third_party\glad\"
Write-Host "5. Ensure structure:"
Write-Host "   third_party\glad\"
Write-Host "   ├── include\glad\glad.h"
Write-Host "   └── src\glad.c"

Set-Location ..

Write-Host ""
Write-Host "Dependencies setup complete!" -ForegroundColor Green
Write-Host "Next: Run build commands" -ForegroundColor Yellow

