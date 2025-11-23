#!/bin/bash
# Test script for PR 16: ImGui UI Framework

set -e

echo "=========================================="
echo "Testing PR 16: ImGui UI Framework"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/ui/ui_manager.h" "src/ui/ui_manager.cpp")
for file in "${FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "${GREEN}✓${NC} $file exists"
    else
        echo -e "${RED}✗${NC} $file missing"
        exit 1
    fi
done

# Test 2: Check if ImGui is mentioned in CMakeLists
if grep -q "imgui" CMakeLists.txt; then
    echo -e "${GREEN}✓${NC} ImGui configured in CMakeLists.txt"
else
    echo -e "${YELLOW}⚠${NC} ImGui may not be configured"
fi

echo -e "\n=========================================="
echo -e "${GREEN}PR 16 Tests Complete${NC}"
echo "=========================================="
echo "Note: Requires ImGui in third_party/imgui"

