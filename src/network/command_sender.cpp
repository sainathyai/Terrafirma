#include "command_sender.h"
#include <iostream>

CommandSender::CommandSender(RoverManager* roverManager)
    : roverManager_(roverManager) {
}

CommandSender::~CommandSender() {
}

bool CommandSender::sendButtonCommand(int roverID, uint8_t buttonStates) {
    if (!roverManager_) {
        return false;
    }

    auto* rover = roverManager_->getRover(roverID);
    if (!rover || !rover->isConnected()) {
        std::cerr << "Error: Rover " << roverID << " not connected" << std::endl;
        return false;
    }

    ssize_t sent = rover->getCmdSocket().send(&buttonStates, 1, rover->getCmdPort());
    if (sent < 0) {
        std::cerr << "Error: Failed to send command to rover " << roverID << std::endl;
        return false;
    }

    return true;
}

bool CommandSender::sendButtonCommandToAll(uint8_t buttonStates) {
    bool allSent = true;
    for (int i = 1; i <= 5; ++i) {
        if (!sendButtonCommand(i, buttonStates)) {
            allSent = false;
        }
    }
    return allSent;
}

