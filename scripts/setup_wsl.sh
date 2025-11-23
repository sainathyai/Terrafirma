#!/bin/bash
# Setup script for WSL (Ubuntu)

set -e

echo "=========================================="
echo "Setting up Rover Visualizer in WSL"
echo "=========================================="

# Update package list
echo "Updating package list..."
sudo apt-get update

# Install build dependencies
echo "Installing build dependencies..."
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev \
    xz-utils \
    x11-apps

# Create third_party directory
echo "Setting up third_party directory..."
mkdir -p third_party
cd third_party

# Clone ImGui
if [ ! -d "imgui" ]; then
    echo "Cloning ImGui..."
    git clone https://github.com/ocornut/imgui.git
else
    echo "ImGui already exists"
fi

# Clone GLM
if [ ! -d "glm" ]; then
    echo "Cloning GLM..."
    git clone https://github.com/g-truc/glm.git
else
    echo "GLM already exists"
fi

cd ..

# GLAD setup
echo ""
echo "=========================================="
echo "GLAD Setup Required"
echo "=========================================="
echo "1. Visit https://glad.dav1d.de/"
echo "2. Configure:"
echo "   - Language: C/C++"
echo "   - Specification: OpenGL"
echo "   - API gl: Version 3.3"
echo "   - Profile: Core"
echo "3. Generate and download"
echo "4. Extract to third_party/glad/"
echo ""
echo "Or we can use system OpenGL loader (modify code)"
echo ""

# Check if GLAD exists
if [ -d "third_party/glad/include/glad" ]; then
    echo "✓ GLAD found"
else
    echo "⚠ GLAD not found - will need to set up"
fi

echo ""
echo "=========================================="
echo "Setup complete!"
echo "=========================================="
echo ""
echo "Next steps:"
echo "1. Setup GLAD (if not using system loader)"
echo "2. Build: mkdir build && cd build && cmake .. && make"
echo "3. Extract data: make extract"
echo "4. Build emulator: make"
echo "5. Run: make run (in one terminal)"
echo "6. Run visualizer: ./bin/RoverVisualizer (in another terminal)"

