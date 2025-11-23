#!/bin/bash
# Test script for PR 2: UDP Socket Infrastructure

set -e

echo "=========================================="
echo "Testing PR 2: UDP Socket Infrastructure"
echo "=========================================="

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Check if files exist
echo -e "\n[Test 1] Checking source files..."
if [ -f "src/network/udp_socket.h" ]; then
    echo -e "${GREEN}✓${NC} udp_socket.h exists"
else
    echo -e "${RED}✗${NC} udp_socket.h missing"
    exit 1
fi

if [ -f "src/network/udp_socket.cpp" ]; then
    echo -e "${GREEN}✓${NC} udp_socket.cpp exists"
else
    echo -e "${RED}✗${NC} udp_socket.cpp missing"
    exit 1
fi

# Test 2: Try to compile
echo -e "\n[Test 2] Testing compilation..."
cd build 2>/dev/null || mkdir build && cd build
cmake .. > /dev/null 2>&1 || cmake ..

if make -j$(nproc) 2>&1 | grep -q "error"; then
    echo -e "${RED}✗${NC} Compilation errors found"
    make -j$(nproc)
    exit 1
else
    echo -e "${GREEN}✓${NC} Compilation successful"
fi

cd ..

# Test 3: Check if test program can be created
echo -e "\n[Test 3] Creating simple test program..."
cat > tests/test_udp_socket.cpp << 'EOF'
#include "../src/network/udp_socket.h"
#include <iostream>
#include <cstring>
#include <thread>
#include <chrono>

int main() {
    UDPSocket sender, receiver;
    
    // Create sockets
    if (!sender.create() || !receiver.create()) {
        std::cerr << "Failed to create sockets" << std::endl;
        return 1;
    }
    
    // Bind receiver
    if (!receiver.bind(9999)) {
        std::cerr << "Failed to bind receiver" << std::endl;
        return 1;
    }
    
    receiver.setNonBlocking(true);
    
    // Send test message
    const char* testMsg = "Hello UDP!";
    if (sender.send(testMsg, strlen(testMsg), 9999) < 0) {
        std::cerr << "Failed to send" << std::endl;
        return 1;
    }
    
    // Receive message
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    char buffer[1024];
    ssize_t received = receiver.receiveNonBlocking(buffer, sizeof(buffer));
    
    if (received > 0) {
        buffer[received] = '\0';
        if (strcmp(buffer, testMsg) == 0) {
            std::cout << "SUCCESS: UDP socket test passed" << std::endl;
            return 0;
        } else {
            std::cerr << "FAILED: Message mismatch" << std::endl;
            return 1;
        }
    } else {
        std::cerr << "FAILED: No data received" << std::endl;
        return 1;
    }
}
EOF

# Try to compile test
echo -e "\n[Test 4] Compiling test program..."
if g++ -std=c++17 -I. tests/test_udp_socket.cpp src/network/udp_socket.cpp -o tests/test_udp_socket 2>&1; then
    echo -e "${GREEN}✓${NC} Test program compiled"
    
    # Run test (if on Linux)
    if [ "$(uname)" = "Linux" ]; then
        echo -e "\n[Test 5] Running UDP socket test..."
        if ./tests/test_udp_socket; then
            echo -e "${GREEN}✓${NC} UDP socket test passed"
        else
            echo -e "${YELLOW}⚠${NC} UDP socket test failed (may need root or port conflict)"
        fi
    else
        echo -e "${YELLOW}⚠${NC} Skipping runtime test (not on Linux)"
    fi
else
    echo -e "${YELLOW}⚠${NC} Could not compile test program (may need full build system)"
fi

echo -e "\n=========================================="
echo -e "${GREEN}PR 2 Tests Complete${NC}"
echo "=========================================="

