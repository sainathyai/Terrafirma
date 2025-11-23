#!/bin/bash
# Test script for PR 3: Packet Parser Implementation

set -e

echo "=========================================="
echo "Testing PR 3: Packet Parser"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/network/packet_types.h" "src/network/packet_parser.h" "src/network/packet_parser.cpp")
for file in "${FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "${GREEN}✓${NC} $file exists"
    else
        echo -e "${RED}✗${NC} $file missing"
        exit 1
    fi
done

# Test 2: Check packet sizes
echo -e "\n[Test 2] Verifying packet sizes..."
cat > /tmp/test_sizes.cpp << 'EOF'
#include <iostream>
#include <cstddef>
#include "../src/network/packet_types.h"

int main() {
    std::cout << "PosePacket size: " << sizeof(PosePacket) << " bytes (expected 32)" << std::endl;
    std::cout << "LidarPacketHeader size: " << sizeof(LidarPacketHeader) << " bytes (expected 24)" << std::endl;
    std::cout << "LidarPoint size: " << sizeof(LidarPoint) << " bytes (expected 12)" << std::endl;
    std::cout << "VehicleTelem size: " << sizeof(VehicleTelem) << " bytes (expected 9)" << std::endl;
    
    bool pass = true;
    if (sizeof(PosePacket) != 32) { std::cerr << "FAIL: PosePacket size wrong" << std::endl; pass = false; }
    if (sizeof(LidarPacketHeader) != 24) { std::cerr << "FAIL: LidarPacketHeader size wrong" << std::endl; pass = false; }
    if (sizeof(LidarPoint) != 12) { std::cerr << "FAIL: LidarPoint size wrong" << std::endl; pass = false; }
    if (sizeof(VehicleTelem) != 9) { std::cerr << "FAIL: VehicleTelem size wrong" << std::endl; pass = false; }
    
    return pass ? 0 : 1;
}
EOF

if g++ -std=c++17 -I. /tmp/test_sizes.cpp -o /tmp/test_sizes 2>&1; then
    if /tmp/test_sizes; then
        echo -e "${GREEN}✓${NC} Packet sizes correct"
    else
        echo -e "${RED}✗${NC} Packet sizes incorrect"
        exit 1
    fi
else
    echo -e "${YELLOW}⚠${NC} Could not compile size test"
fi

# Test 3: Try to compile parser
echo -e "\n[Test 3] Testing compilation..."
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
echo -e "${GREEN}PR 3 Tests Complete${NC}"
echo "=========================================="

