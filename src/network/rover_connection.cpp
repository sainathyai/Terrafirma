#include "rover_connection.h"
#include <iostream>

RoverConnection::RoverConnection(int roverID) 
    : roverID_(roverID), isConnected_(false) {
    calculatePorts();
}

RoverConnection::~RoverConnection() {
}

void RoverConnection::calculatePorts() {
    posePort_ = 9000 + roverID_;
    lidarPort_ = 10000 + roverID_;
    telemPort_ = 11000 + roverID_;
    cmdPort_ = 8000 + roverID_;
}

bool RoverConnection::initialize() {
    // Create sockets
    poseSocket_ = std::make_unique<UDPSocket>();
    lidarSocket_ = std::make_unique<UDPSocket>();
    telemSocket_ = std::make_unique<UDPSocket>();
    cmdSocket_ = std::make_unique<UDPSocket>();

    // Create UDP sockets
    if (!poseSocket_->create() || !lidarSocket_->create() || 
        !telemSocket_->create() || !cmdSocket_->create()) {
        std::cerr << "Error: Failed to create sockets for rover " << roverID_ << std::endl;
        return false;
    }

    // Bind receiving sockets to ports (required to receive UDP data)
    // The emulator sends to these ports, we bind to receive from them
    if (!poseSocket_->bind(posePort_)) {
        std::cerr << "Error: Failed to bind pose socket to port " << posePort_ 
                  << " for rover " << roverID_ << std::endl;
        return false;
    }
    
    if (!lidarSocket_->bind(lidarPort_)) {
        std::cerr << "Error: Failed to bind LiDAR socket to port " << lidarPort_ 
                  << " for rover " << roverID_ << std::endl;
        return false;
    }
    
    if (!telemSocket_->bind(telemPort_)) {
        std::cerr << "Error: Failed to bind telemetry socket to port " << telemPort_ 
                  << " for rover " << roverID_ << std::endl;
        return false;
    }

    // Set non-blocking mode for receiving
    poseSocket_->setNonBlocking(true);
    lidarSocket_->setNonBlocking(true);
    telemSocket_->setNonBlocking(true);

    isConnected_ = true;
    return true;
}

