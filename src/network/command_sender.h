#ifndef COMMAND_SENDER_H
#define COMMAND_SENDER_H

#include "rover_connection.h"
#include "rover_manager.h"
#include <cstdint>

class CommandSender {
public:
    CommandSender(RoverManager* roverManager);
    ~CommandSender();

    // Send button command to rover
    bool sendButtonCommand(int roverID, uint8_t buttonStates);

    // Send button command to all rovers
    bool sendButtonCommandToAll(uint8_t buttonStates);

private:
    RoverManager* roverManager_;
};

#endif // COMMAND_SENDER_H

