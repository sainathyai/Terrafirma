#ifndef PACKET_TYPES_H
#define PACKET_TYPES_H

#include <cstdint>
#include <cstddef>

// Maximum LiDAR points per packet
static constexpr size_t MAX_LIDAR_POINTS_PER_PACKET = 100;

#pragma pack(push, 1)

// Pose packet structure (32 bytes)
struct PosePacket {
    double timestamp;    // Seconds since emulator start
    float  posX;         // X position
    float  posY;         // Y position
    float  posZ;         // Z position
    float  rotXdeg;      // Roll (degrees)
    float  rotYdeg;      // Pitch (degrees)
    float  rotZdeg;      // Yaw (degrees)
};

// LiDAR packet header (24 bytes)
struct LidarPacketHeader {
    double   timestamp;       // Same as PosePacket timestamp
    uint32_t chunkIndex;      // Which chunk (0-based)
    uint32_t totalChunks;     // Total chunks for this scan
    uint32_t pointsInThisChunk;
};

// LiDAR point (12 bytes)
struct LidarPoint {
    float x;
    float y;
    float z;
};

// Vehicle telemetry (9 bytes)
struct VehicleTelem {
    double timestamp;   // Same as PosePacket timestamp
    uint8_t buttonStates; // Bitfield: bits 0-3 = buttons 0-3
};

#pragma pack(pop)

// Helper functions for button states
inline bool getButtonState(uint8_t buttonStates, uint8_t buttonIndex) {
    return (buttonStates & (1 << buttonIndex)) != 0;
}

inline uint8_t setButtonState(uint8_t buttonStates, uint8_t buttonIndex, bool state) {
    if (state) {
        return buttonStates | (1 << buttonIndex);
    } else {
        return buttonStates & ~(1 << buttonIndex);
    }
}

#endif // PACKET_TYPES_H

