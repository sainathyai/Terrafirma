#ifndef ROVER_STATE_H
#define ROVER_STATE_H

#include <cstdint>
#include <mutex>
#include <vector>
#include <glm/glm.hpp>

struct RoverState {
    int roverID;
    glm::vec3 position;      // X, Y, Z position
    glm::vec3 rotation;      // Roll, Pitch, Yaw in degrees
    uint8_t buttonStates;    // Bitfield for buttons 0-3
    double timestamp;        // Last update timestamp
    bool isValid;            // Whether state has been updated

    RoverState() : roverID(0), position(0.0f), rotation(0.0f), 
                   buttonStates(0), timestamp(0.0), isValid(false) {}
};

class RoverStateManager {
public:
    RoverStateManager();
    ~RoverStateManager();

    // Update rover state (thread-safe)
    void updatePose(int roverID, const glm::vec3& position, const glm::vec3& rotation, double timestamp);
    void updateButtons(int roverID, uint8_t buttonStates, double timestamp);

    // Get rover state (thread-safe)
    RoverState getState(int roverID) const;
    bool isValid(int roverID) const;

    // Get all states
    std::vector<RoverState> getAllStates() const;

private:
    static constexpr int NUM_ROVERS = 5;
    mutable std::mutex mutex_;
    RoverState states_[NUM_ROVERS];
};

#endif // ROVER_STATE_H

