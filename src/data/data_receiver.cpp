#include "data_receiver.h"
#include "../network/packet_parser.h"
#include <iostream>
#include <chrono>

DataReceiver::DataReceiver(RoverManager* roverManager)
    : roverManager_(roverManager), running_(false) {
}

DataReceiver::~DataReceiver() {
    stop();
}

bool DataReceiver::start() {
    if (running_) {
        return false;
    }

    running_ = true;
    receiverThread_ = std::thread(&DataReceiver::receiverLoop, this);
    return true;
}

void DataReceiver::stop() {
    if (!running_) {
        return;
    }

    running_ = false;
    if (receiverThread_.joinable()) {
        receiverThread_.join();
    }
}

void DataReceiver::receiverLoop() {
    constexpr size_t BUFFER_SIZE = 65536; // Max UDP packet size
    uint8_t buffer[BUFFER_SIZE];

    while (running_) {
        // Receive from all rovers
        auto rovers = roverManager_->getAllRovers();
        for (auto* rover : rovers) {
            if (rover && rover->isConnected()) {
                receiveFromRover(rover);
            }
        }

        // Small sleep to prevent CPU spinning
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void DataReceiver::receiveFromRover(RoverConnection* rover) {
    constexpr size_t BUFFER_SIZE = 65536;
    uint8_t buffer[BUFFER_SIZE];

    // Receive pose data
    ssize_t received = rover->getPoseSocket().receiveNonBlocking(buffer, BUFFER_SIZE);
    if (received > 0) {
        ReceivedPacket packet;
        packet.roverID = rover->getRoverID();
        packet.type = PacketType::POSE;
        packet.data.assign(buffer, buffer + received);
        poseQueue_.push(std::move(packet));
    }

    // Receive LiDAR data
    received = rover->getLidarSocket().receiveNonBlocking(buffer, BUFFER_SIZE);
    if (received > 0) {
        ReceivedPacket packet;
        packet.roverID = rover->getRoverID();
        packet.type = PacketType::LIDAR;
        packet.data.assign(buffer, buffer + received);
        lidarQueue_.push(std::move(packet));
    }

    // Receive telemetry data
    received = rover->getTelemSocket().receiveNonBlocking(buffer, BUFFER_SIZE);
    if (received > 0) {
        ReceivedPacket packet;
        packet.roverID = rover->getRoverID();
        packet.type = PacketType::TELEM;
        packet.data.assign(buffer, buffer + received);
        telemQueue_.push(std::move(packet));
    }
}

