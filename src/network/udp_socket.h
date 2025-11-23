#ifndef UDP_SOCKET_H
#define UDP_SOCKET_H

#include <cstddef>
#include <cstdint>
#include <string>

class UDPSocket {
public:
    UDPSocket();
    ~UDPSocket();

    // Disable copy constructor and assignment
    UDPSocket(const UDPSocket&) = delete;
    UDPSocket& operator=(const UDPSocket&) = delete;

    // Create a UDP socket
    bool create();

    // Bind socket to a specific port (for receiving)
    bool bind(uint16_t port);

    // Set socket to non-blocking mode
    bool setNonBlocking(bool nonBlocking);

    // Send data to specified port on localhost
    ssize_t send(const void* data, size_t size, uint16_t port);

    // Receive data (blocking)
    ssize_t receive(void* buffer, size_t bufferSize);

    // Receive data (non-blocking, returns 0 if no data available)
    ssize_t receiveNonBlocking(void* buffer, size_t bufferSize);

    // Get the socket file descriptor
    int getSocket() const { return socketFd_; }

    // Check if socket is valid
    bool isValid() const { return socketFd_ >= 0; }

    // Close the socket
    void close();

private:
    int socketFd_;
    bool isBound_;
    static constexpr const char* LOOPBACK_ADDR = "127.0.0.1";
};

#endif // UDP_SOCKET_H

