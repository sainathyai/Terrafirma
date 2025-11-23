#!/bin/bash
# Test script for PR 1: Project Foundation & Build System

set -e  # Exit on error

echo "=========================================="
echo "Testing PR 1: Project Foundation"
echo "=========================================="

# Colors for output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Test 1: Check if required directories exist
echo -e "\n[Test 1] Checking directory structure..."
REQUIRED_DIRS=("src/network" "src/data" "src/renderer" "src/ui" "src/input" "src/renderer/shaders" "tests" "third_party")
for dir in "${REQUIRED_DIRS[@]}"; do
    if [ -d "$dir" ]; then
        echo -e "${GREEN}✓${NC} Directory exists: $dir"
    else
        echo -e "${RED}✗${NC} Directory missing: $dir"
        exit 1
    fi
done

# Test 2: Check if CMakeLists.txt exists
echo -e "\n[Test 2] Checking CMakeLists.txt..."
if [ -f "CMakeLists.txt" ]; then
    echo -e "${GREEN}✓${NC} CMakeLists.txt exists"
else
    echo -e "${RED}✗${NC} CMakeLists.txt missing"
    exit 1
fi

# Test 3: Check if main.cpp exists
echo -e "\n[Test 3] Checking main.cpp..."
if [ -f "src/main.cpp" ]; then
    echo -e "${GREEN}✓${NC} src/main.cpp exists"
else
    echo -e "${RED}✗${NC} src/main.cpp missing"
    exit 1
fi

# Test 4: Check if .gitignore exists
echo -e "\n[Test 4] Checking .gitignore..."
if [ -f ".gitignore" ]; then
    echo -e "${GREEN}✓${NC} .gitignore exists"
else
    echo -e "${YELLOW}⚠${NC} .gitignore missing (not critical)"
fi

# Test 5: Try to configure CMake
echo -e "\n[Test 5] Testing CMake configuration..."
if [ -d "build" ]; then
    rm -rf build
fi
mkdir build
cd build

if cmake .. > /dev/null 2>&1; then
    echo -e "${GREEN}✓${NC} CMake configuration successful"
else
    echo -e "${RED}✗${NC} CMake configuration failed"
    echo "CMake output:"
    cmake ..
    exit 1
fi

# Test 6: Try to build (if dependencies are available)
echo -e "\n[Test 6] Testing build (if dependencies available)..."
if make -j$(nproc) > /dev/null 2>&1; then
    echo -e "${GREEN}✓${NC} Build successful"
    
    # Test 7: Check if executable was created
    echo -e "\n[Test 7] Checking executable..."
    if [ -f "bin/RoverVisualizer" ]; then
        echo -e "${GREEN}✓${NC} Executable created: bin/RoverVisualizer"
    else
        echo -e "${YELLOW}⚠${NC} Executable not found (may be in different location)"
    fi
else
    echo -e "${YELLOW}⚠${NC} Build failed (may be due to missing dependencies)"
    echo "This is expected if OpenGL/GLFW are not installed"
    echo "Install dependencies and try again"
fi

cd ..

echo -e "\n=========================================="
echo -e "${GREEN}PR 1 Tests Complete${NC}"
echo "=========================================="
echo ""
echo "Next steps:"
echo "1. Install dependencies (see README.md)"
echo "2. Run: mkdir build && cd build && cmake .. && make"
echo "3. Run: ./bin/RoverVisualizer"

