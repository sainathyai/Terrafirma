#!/bin/bash
# Test script for PR 6-8: Data Layer Components

set -e

echo "=========================================="
echo "Testing PR 6-8: Data Layer"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/data/rover_state.h" "src/data/rover_state.cpp"
       "src/data/chunk_reassembler.h" "src/data/chunk_reassembler.cpp"
       "src/data/point_cloud.h" "src/data/point_cloud.cpp")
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
    echo -e "${RED}✗${NC} Compilation errors found"
    make -j$(nproc) 2>&1 | head -20
    exit 1
else
    echo -e "${GREEN}✓${NC} Compilation successful"
fi

cd ..

echo -e "\n=========================================="
echo -e "${GREEN}PR 6-8 Tests Complete${NC}"
echo "=========================================="

