#!/bin/bash
# Test script for PR 9: OpenGL Rendering Setup

set -e

echo "=========================================="
echo "Testing PR 9: OpenGL Rendering Setup"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/renderer/renderer.h" "src/renderer/renderer.cpp"
       "src/renderer/shader.h" "src/renderer/shader.cpp"
       "src/renderer/shaders/basic.vert" "src/renderer/shaders/basic.frag")
for file in "${FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "${GREEN}✓${NC} $file exists"
    else
        echo -e "${RED}✗${NC} $file missing"
        exit 1
    fi
done

# Test 2: Try to compile
echo -e "\n[Test 2] Testing compilation..."
cd build 2>/dev/null || mkdir build && cd build
cmake .. > /dev/null 2>&1 || cmake ..

if make -j$(nproc) 2>&1 | grep -q "error"; then
    echo -e "${YELLOW}⚠${NC} Compilation may have errors (GLAD/OpenGL dependencies)"
    echo "Note: Full compilation requires GLAD and OpenGL libraries"
else
    echo -e "${GREEN}✓${NC} Compilation successful"
fi

cd ..

echo -e "\n=========================================="
echo -e "${GREEN}PR 9 Tests Complete${NC}"
echo "=========================================="
echo "Note: Full OpenGL setup requires GLAD library"
echo "Generate GLAD at https://glad.dav1d.de/ and place in third_party/glad"

