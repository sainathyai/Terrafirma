#!/bin/bash
# Test script for PR 5: Data Reception Thread

set -e

echo "=========================================="
echo "Testing PR 5: Data Reception Thread"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/data/thread_safe_queue.h" "src/data/data_receiver.h" "src/data/data_receiver.cpp")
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
echo -e "${GREEN}PR 5 Tests Complete${NC}"
echo "=========================================="

