#!/bin/bash
# Build Script for Rover Visualizer
# Builds both the visualizer and the emulator

set -e

echo "=========================================="
echo "  Rover Visualizer - Build"
echo "=========================================="

# Get the script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Clean previous build if requested
if [ "$1" == "clean" ]; then
    echo "Cleaning previous build..."
    rm -rf build
    rm -f rover_emulator
fi

echo ""
echo "[1/2] Building Rover Visualizer..."
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
cd ..

echo ""
echo "[2/2] Building Rover Emulator..."
g++ -O2 -o rover_emulator emulator/rover_emulator.cpp -lpthread

echo ""
echo "=========================================="
echo "  Build Complete!"
echo "=========================================="
echo ""
echo "Executables:"
echo "  - Visualizer: build/bin/RoverVisualizer"
echo "  - Emulator:   rover_emulator"
echo ""
echo "Run with: ./run.sh"
echo ""

