#include "rover_state.h"
#include <algorithm>

RoverStateManager::RoverStateManager() {
    for (int i = 0; i < NUM_ROVERS; ++i) {
        states_[i].roverID = i + 1;
    }
}

RoverStateManager::~RoverStateManager() {
}

void RoverStateManager::updatePose(int roverID, const glm::vec3& position, 
                                   const glm::vec3& rotation, double timestamp) {
    if (roverID < 1 || roverID > NUM_ROVERS) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    RoverState& state = states_[roverID - 1];
    state.position = position;
    state.rotation = rotation;
    state.timestamp = timestamp;
    state.isValid = true;
}

void RoverStateManager::updateButtons(int roverID, uint8_t buttonStates, double timestamp) {
    if (roverID < 1 || roverID > NUM_ROVERS) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    RoverState& state = states_[roverID - 1];
    state.buttonStates = buttonStates;
    if (timestamp > state.timestamp) {
        state.timestamp = timestamp;
    }
}

RoverState RoverStateManager::getState(int roverID) const {
    if (roverID < 1 || roverID > NUM_ROVERS) {
        return RoverState();
    }

    std::lock_guard<std::mutex> lock(mutex_);
    return states_[roverID - 1];
}

bool RoverStateManager::isValid(int roverID) const {
    if (roverID < 1 || roverID > NUM_ROVERS) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    return states_[roverID - 1].isValid;
}

std::vector<RoverState> RoverStateManager::getAllStates() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::vector<RoverState>(states_, states_ + NUM_ROVERS);
}

