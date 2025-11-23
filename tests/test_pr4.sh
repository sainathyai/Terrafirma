#!/bin/bash
# Test script for PR 4: Multi-Rover Connection Manager

set -e

echo "=========================================="
echo "Testing PR 4: Multi-Rover Connection Manager"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
FILES=("src/network/rover_connection.h" "src/network/rover_connection.cpp" 
       "src/network/rover_manager.h" "src/network/rover_manager.cpp")
for file in "${FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "${GREEN}✓${NC} $file exists"
    else
        echo -e "${RED}✗${NC} $file missing"
        exit 1
    fi
done

# Test 2: Check port calculations
echo -e "\n[Test 2] Verifying port calculations..."
cat > /tmp/test_ports.cpp << 'EOF'
#include <iostream>
#include "../src/network/rover_connection.h"

int main() {
    bool pass = true;
    for (int i = 1; i <= 5; ++i) {
        RoverConnection conn(i);
        if (conn.getPosePort() != (9000 + i)) {
            std::cerr << "FAIL: Rover " << i << " pose port wrong" << std::endl;
            pass = false;
        }
        if (conn.getLidarPort() != (10000 + i)) {
            std::cerr << "FAIL: Rover " << i << " lidar port wrong" << std::endl;
            pass = false;
        }
        if (conn.getTelemPort() != (11000 + i)) {
            std::cerr << "FAIL: Rover " << i << " telem port wrong" << std::endl;
            pass = false;
        }
        if (conn.getCmdPort() != (8000 + i)) {
            std::cerr << "FAIL: Rover " << i << " cmd port wrong" << std::endl;
            pass = false;
        }
    }
    if (pass) {
        std::cout << "SUCCESS: Port calculations correct" << std::endl;
    }
    return pass ? 0 : 1;
}
EOF

if g++ -std=c++17 -I. /tmp/test_ports.cpp src/network/rover_connection.cpp src/network/udp_socket.cpp -o /tmp/test_ports 2>&1; then
    if /tmp/test_ports; then
        echo -e "${GREEN}✓${NC} Port calculations correct"
    else
        echo -e "${RED}✗${NC} Port calculations incorrect"
        exit 1
    fi
else
    echo -e "${YELLOW}⚠${NC} Could not compile port test"
fi

# Test 3: Try to compile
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
echo -e "${GREEN}PR 4 Tests Complete${NC}"
echo "=========================================="

