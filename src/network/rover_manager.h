#ifndef ROVER_MANAGER_H
#define ROVER_MANAGER_H

#include "rover_connection.h"
#include <vector>
#include <memory>
#include <map>

class RoverManager {
public:
    RoverManager();
    ~RoverManager();

    // Initialize all rover connections
    bool initialize();

    // Get rover connection by ID (1-5)
    RoverConnection* getRover(int roverID);

    // Get all rovers
    std::vector<RoverConnection*> getAllRovers();

    // Check if all rovers are connected
    bool allConnected() const;

    // Get connection status
    std::map<int, bool> getConnectionStatus() const;

private:
    static constexpr int NUM_ROVERS = 5;
    std::vector<std::unique_ptr<RoverConnection>> rovers_;
};

#endif // ROVER_MANAGER_H

