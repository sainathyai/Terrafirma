#!/bin/bash
# Quick test script - checks setup and builds

set -e

echo "=========================================="
echo "Quick Test - Setup Verification"
echo "=========================================="

# Check dependencies
echo "Checking dependencies..."

check_cmd() {
    if command -v $1 &> /dev/null; then
        echo "✓ $1 found: $(command -v $1)"
        return 0
    else
        echo "✗ $1 not found"
        return 1
    fi
}

MISSING=0

check_cmd cmake || MISSING=1
check_cmd make || MISSING=1
check_cmd g++ || MISSING=1
check_cmd git || MISSING=1

if [ $MISSING -eq 1 ]; then
    echo ""
    echo "Missing dependencies. Install with:"
    echo "sudo apt-get install -y build-essential cmake git"
    exit 1
fi

# Check libraries
echo ""
echo "Checking libraries..."
if pkg-config --exists glfw3; then
    echo "✓ GLFW3 found"
else
    echo "⚠ GLFW3 not found via pkg-config (may still work)"
fi

# Check third-party
echo ""
echo "Checking third-party libraries..."
if [ -d "third_party/imgui" ]; then
    echo "✓ ImGui found"
else
    echo "⚠ ImGui not found - will clone"
    mkdir -p third_party
    cd third_party
    git clone https://github.com/ocornut/imgui.git
    cd ..
fi

if [ -d "third_party/glm" ]; then
    echo "✓ GLM found"
else
    echo "⚠ GLM not found - will clone"
    mkdir -p third_party
    cd third_party
    git clone https://github.com/g-truc/glm.git
    cd ..
fi

# Test build
echo ""
echo "=========================================="
echo "Testing Build"
echo "=========================================="

if [ -d "build" ]; then
    rm -rf build
fi

mkdir -p build
cd build

echo "Running CMake..."
cmake .. || {
    echo "CMake failed!"
    exit 1
}

echo "Building..."
make -j$(nproc) || {
    echo "Build failed!"
    exit 1
}

if [ -f "bin/RoverVisualizer" ]; then
    echo ""
    echo "=========================================="
    echo "✓ BUILD SUCCESSFUL!"
    echo "=========================================="
    echo "Executable: build/bin/RoverVisualizer"
    echo ""
    echo "Next steps:"
    echo "1. Extract data: make extract"
    echo "2. Build emulator: make"
    echo "3. Run emulator: make run (in one terminal)"
    echo "4. Run visualizer: ./bin/RoverVisualizer (in another)"
else
    echo "Build completed but executable not found!"
    exit 1
fi

