#include "udp_socket.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <iostream>
#include <cerrno>

UDPSocket::UDPSocket() : socketFd_(-1), isBound_(false) {
}

UDPSocket::~UDPSocket() {
    close();
}

bool UDPSocket::create() {
    if (socketFd_ >= 0) {
        close();
    }

    socketFd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketFd_ < 0) {
        std::cerr << "Error: Failed to create UDP socket: " << strerror(errno) << std::endl;
        return false;
    }

    // Allow socket reuse
    int opt = 1;
    if (setsockopt(socketFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "Warning: Failed to set SO_REUSEADDR: " << strerror(errno) << std::endl;
    }

    return true;
}

bool UDPSocket::bind(uint16_t port) {
    if (socketFd_ < 0) {
        if (!create()) {
            return false;
        }
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(socketFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Error: Failed to bind socket to port " << port 
                  << ": " << strerror(errno) << std::endl;
        return false;
    }

    isBound_ = true;
    return true;
}

bool UDPSocket::setNonBlocking(bool nonBlocking) {
    if (socketFd_ < 0) {
        return false;
    }

    int flags = fcntl(socketFd_, F_GETFL, 0);
    if (flags < 0) {
        std::cerr << "Error: Failed to get socket flags: " << strerror(errno) << std::endl;
        return false;
    }

    if (nonBlocking) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

    if (fcntl(socketFd_, F_SETFL, flags) < 0) {
        std::cerr << "Error: Failed to set socket flags: " << strerror(errno) << std::endl;
        return false;
    }

    return true;
}

ssize_t UDPSocket::send(const void* data, size_t size, uint16_t port) {
    if (socketFd_ < 0) {
        std::cerr << "Error: Socket not created" << std::endl;
        return -1;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(LOOPBACK_ADDR);

    ssize_t sent = sendto(socketFd_, data, size, 0,
                          reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    
    if (sent < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "Error: Failed to send data: " << strerror(errno) << std::endl;
        }
        return -1;
    }

    return sent;
}

ssize_t UDPSocket::receive(void* buffer, size_t bufferSize) {
    if (socketFd_ < 0) {
        return -1;
    }

    sockaddr_in fromAddr;
    socklen_t fromLen = sizeof(fromAddr);
    
    ssize_t received = recvfrom(socketFd_, buffer, bufferSize, 0,
                                 reinterpret_cast<sockaddr*>(&fromAddr), &fromLen);
    
    if (received < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "Error: Failed to receive data: " << strerror(errno) << std::endl;
        }
        return -1;
    }

    return received;
}

ssize_t UDPSocket::receiveNonBlocking(void* buffer, size_t bufferSize) {
    // Ensure non-blocking mode
    bool wasNonBlocking = (fcntl(socketFd_, F_GETFL, 0) & O_NONBLOCK) != 0;
    if (!wasNonBlocking) {
        setNonBlocking(true);
    }

    ssize_t result = receive(buffer, bufferSize);

    // Restore original blocking mode if needed
    if (!wasNonBlocking) {
        setNonBlocking(false);
    }

    return result;
}

void UDPSocket::close() {
    if (socketFd_ >= 0) {
        ::close(socketFd_);
        socketFd_ = -1;
        isBound_ = false;
    }
}

