#ifndef PACKET_PARSER_H
#define PACKET_PARSER_H

#include "packet_types.h"
#include <cstddef>
#include <vector>

enum class PacketType {
    UNKNOWN,
    POSE,
    LIDAR,
    TELEM
};

class PacketParser {
public:
    // Parse a pose packet from raw data
    static bool parsePose(const uint8_t* data, size_t size, PosePacket& packet);

    // Parse a LiDAR packet from raw data
    static bool parseLidar(const uint8_t* data, size_t size, LidarPacketHeader& header, 
                          std::vector<LidarPoint>& points);

    // Parse a telemetry packet from raw data
    static bool parseTelem(const uint8_t* data, size_t size, VehicleTelem& telem);

    // Validate packet size
    static bool validatePosePacket(size_t size);
    static bool validateLidarPacket(size_t size, uint32_t pointsInChunk);
    static bool validateTelemPacket(size_t size);

    // Detect packet type from size (heuristic)
    static PacketType detectPacketType(size_t size);
};

#endif // PACKET_PARSER_H

