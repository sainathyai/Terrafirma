#include "rover_manager.h"
#include <iostream>

RoverManager::RoverManager() {
    // Create connections for all 5 rovers
    for (int i = 1; i <= NUM_ROVERS; ++i) {
        rovers_.push_back(std::make_unique<RoverConnection>(i));
    }
}

RoverManager::~RoverManager() {
}

bool RoverManager::initialize() {
    bool allInitialized = true;
    for (auto& rover : rovers_) {
        if (!rover->initialize()) {
            std::cerr << "Warning: Failed to initialize rover " << rover->getRoverID() << std::endl;
            allInitialized = false;
        } else {
            std::cout << "Initialized rover " << rover->getRoverID() << std::endl;
        }
    }
    return allInitialized;
}

RoverConnection* RoverManager::getRover(int roverID) {
    if (roverID < 1 || roverID > NUM_ROVERS) {
        return nullptr;
    }
    return rovers_[roverID - 1].get();
}

std::vector<RoverConnection*> RoverManager::getAllRovers() {
    std::vector<RoverConnection*> result;
    for (auto& rover : rovers_) {
        result.push_back(rover.get());
    }
    return result;
}

bool RoverManager::allConnected() const {
    for (const auto& rover : rovers_) {
        if (!rover->isConnected()) {
            return false;
        }
    }
    return true;
}

std::map<int, bool> RoverManager::getConnectionStatus() const {
    std::map<int, bool> status;
    for (const auto& rover : rovers_) {
        status[rover->getRoverID()] = rover->isConnected();
    }
    return status;
}

