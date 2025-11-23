#ifndef CHUNK_REASSEMBLER_H
#define CHUNK_REASSEMBLER_H

#include "../network/packet_types.h"
#include <map>
#include <vector>
#include <chrono>
#include <mutex>

struct ChunkBuffer {
    std::map<uint32_t, std::vector<LidarPoint>> chunks;
    double timestamp;
    uint32_t totalChunks;
    std::chrono::steady_clock::time_point receivedTime;
    int roverID;
};

class ChunkReassembler {
public:
    ChunkReassembler();
    ~ChunkReassembler();

    // Add a chunk
    bool addChunk(int roverID, const LidarPacketHeader& header, 
                  const std::vector<LidarPoint>& points);

    // Check if a complete point cloud is ready
    bool isComplete(int roverID, double timestamp);

    // Get complete point cloud
    std::vector<LidarPoint> getCompleteCloud(int roverID, double timestamp);

    // Cleanup old incomplete chunks (older than timeout seconds)
    void cleanupOldChunks(double timeoutSeconds = 1.0);

private:
    std::mutex mutex_;
    std::map<int, std::map<double, ChunkBuffer>> buffers_; // roverID -> timestamp -> buffer

    std::string getKey(int roverID, double timestamp) const;
};

#endif // CHUNK_REASSEMBLER_H

