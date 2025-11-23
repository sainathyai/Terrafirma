#!/bin/bash
# Run setup and build in WSL

set -e

echo "=========================================="
echo "Rover Visualizer - WSL Setup"
echo "=========================================="

# Run setup
echo "Running setup..."
chmod +x scripts/setup_wsl.sh
./scripts/setup_wsl.sh

# Test build
echo ""
echo "Testing build..."
chmod +x scripts/test_build.sh
./scripts/test_build.sh

echo ""
echo "=========================================="
echo "Setup and build complete!"
echo "=========================================="

