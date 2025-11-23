#!/bin/bash
# Test build script

set -e

echo "=========================================="
echo "Testing Build"
echo "=========================================="

# Clean previous build
if [ -d "build" ]; then
    echo "Cleaning previous build..."
    rm -rf build
fi

# Create build directory
mkdir -p build
cd build

# Configure
echo "Configuring with CMake..."
cmake .. || {
    echo "CMake configuration failed!"
    exit 1
}

# Build
echo "Building..."
make -j$(nproc) || {
    echo "Build failed!"
    exit 1
}

# Check if executable exists
if [ -f "bin/RoverVisualizer" ]; then
    echo ""
    echo "=========================================="
    echo "✓ Build successful!"
    echo "=========================================="
    echo "Executable: build/bin/RoverVisualizer"
    echo ""
    echo "To test:"
    echo "1. Extract data: make extract"
    echo "2. Build emulator: make"
    echo "3. Run emulator: make run"
    echo "4. Run visualizer: ./bin/RoverVisualizer"
else
    echo "Build completed but executable not found!"
    exit 1
fi

