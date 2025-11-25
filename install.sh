#!/bin/bash
# Ubuntu Installation Script for Rover Visualizer
# Tested on Ubuntu 22.04

set -e

echo "=========================================="
echo "  Rover Visualizer - Ubuntu Installation"
echo "=========================================="

# Check if running as root for apt commands
if [ "$EUID" -ne 0 ]; then
    SUDO="sudo"
else
    SUDO=""
fi

echo ""
echo "[1/4] Installing system dependencies..."
$SUDO apt-get update
$SUDO apt-get install -y \
    build-essential \
    cmake \
    git \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev \
    mesa-utils \
    xorg-dev

echo ""
echo "[2/4] Setting up third-party libraries..."
mkdir -p third_party
cd third_party

# Clone ImGui if not present
if [ ! -d "imgui" ]; then
    echo "Cloning ImGui..."
    git clone --depth 1 https://github.com/ocornut/imgui.git
else
    echo "ImGui already exists, skipping..."
fi

# Clone GLM if not present
if [ ! -d "glm" ]; then
    echo "Cloning GLM..."
    git clone --depth 1 https://github.com/g-truc/glm.git
else
    echo "GLM already exists, skipping..."
fi

cd ..

echo ""
echo "[3/4] Extracting rover data files..."
cd data
for file in *.tar.xz; do
    if [ -f "$file" ]; then
        base="${file%.tar.xz}"
        if [ ! -f "$base" ]; then
            echo "Extracting $file..."
            tar -xJf "$file"
        else
            echo "$base already extracted, skipping..."
        fi
    fi
done
cd ..

echo ""
echo "[4/4] Verifying OpenGL..."
if command -v glxinfo &> /dev/null; then
    GL_VERSION=$(glxinfo 2>/dev/null | grep "OpenGL version" | head -1 || echo "Unable to detect")
    echo "OpenGL: $GL_VERSION"
else
    echo "Note: glxinfo not available, but OpenGL should work if you have a display"
fi

echo ""
echo "=========================================="
echo "  Installation Complete!"
echo "=========================================="
echo ""
echo "Next steps:"
echo "  1. Build the project:   ./build.sh"
echo "  2. Run the application: ./run.sh"
echo ""

