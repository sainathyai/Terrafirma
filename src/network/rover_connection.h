#ifndef ROVER_CONNECTION_H
#define ROVER_CONNECTION_H

#include "udp_socket.h"
#include <cstdint>
#include <memory>

class RoverConnection {
public:
    RoverConnection(int roverID);
    ~RoverConnection();

    // Initialize all sockets
    bool initialize();

    // Get rover ID
    int getRoverID() const { return roverID_; }

    // Get sockets
    UDPSocket& getPoseSocket() { return *poseSocket_; }
    UDPSocket& getLidarSocket() { return *lidarSocket_; }
    UDPSocket& getTelemSocket() { return *telemSocket_; }
    UDPSocket& getCmdSocket() { return *cmdSocket_; }

    // Get ports
    uint16_t getPosePort() const { return posePort_; }
    uint16_t getLidarPort() const { return lidarPort_; }
    uint16_t getTelemPort() const { return telemPort_; }
    uint16_t getCmdPort() const { return cmdPort_; }

    // Check if connected
    bool isConnected() const { return isConnected_; }
    void setConnected(bool connected) { isConnected_ = connected; }

private:
    int roverID_;
    bool isConnected_;

    // Ports
    uint16_t posePort_;
    uint16_t lidarPort_;
    uint16_t telemPort_;
    uint16_t cmdPort_;

    // Sockets
    std::unique_ptr<UDPSocket> poseSocket_;
    std::unique_ptr<UDPSocket> lidarSocket_;
    std::unique_ptr<UDPSocket> telemSocket_;
    std::unique_ptr<UDPSocket> cmdSocket_;

    void calculatePorts();
};

#endif // ROVER_CONNECTION_H

