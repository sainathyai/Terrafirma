#ifndef DATA_RECEIVER_H
#define DATA_RECEIVER_H

#include "../network/rover_manager.h"
#include "../network/packet_parser.h"
#include "thread_safe_queue.h"
#include <thread>
#include <atomic>
#include <memory>
#include <vector>
#include <cstdint>

struct ReceivedPacket {
    int roverID;
    PacketType type;
    std::vector<uint8_t> data;
};

class DataReceiver {
public:
    DataReceiver(RoverManager* roverManager);
    ~DataReceiver();

    // Start receiving thread
    bool start();

    // Stop receiving thread
    void stop();

    // Get queues
    ThreadSafeQueue<ReceivedPacket>& getPoseQueue() { return poseQueue_; }
    ThreadSafeQueue<ReceivedPacket>& getLidarQueue() { return lidarQueue_; }
    ThreadSafeQueue<ReceivedPacket>& getTelemQueue() { return telemQueue_; }

    // Check if running
    bool isRunning() const { return running_; }

private:
    RoverManager* roverManager_;
    std::thread receiverThread_;
    std::atomic<bool> running_;

    ThreadSafeQueue<ReceivedPacket> poseQueue_;
    ThreadSafeQueue<ReceivedPacket> lidarQueue_;
    ThreadSafeQueue<ReceivedPacket> telemQueue_;

    void receiverLoop();
    void receiveFromRover(RoverConnection* rover);
};

#endif // DATA_RECEIVER_H

