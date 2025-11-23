#include "packet_parser.h"
#include <cstring>
#include <iostream>
#include <algorithm>

bool PacketParser::parsePose(const uint8_t* data, size_t size, PosePacket& packet) {
    if (!validatePosePacket(size)) {
        return false;
    }

    std::memcpy(&packet, data, sizeof(PosePacket));
    return true;
}

bool PacketParser::parseLidar(const uint8_t* data, size_t size, LidarPacketHeader& header,
                               std::vector<LidarPoint>& points) {
    // Minimum size is header size
    if (size < sizeof(LidarPacketHeader)) {
        return false;
    }

    // Parse header
    std::memcpy(&header, data, sizeof(LidarPacketHeader));

    // Validate header
    if (header.chunkIndex >= header.totalChunks) {
        std::cerr << "Error: Invalid chunk index " << header.chunkIndex 
                  << " (total: " << header.totalChunks << ")" << std::endl;
        return false;
    }

    if (header.pointsInThisChunk > MAX_LIDAR_POINTS_PER_PACKET) {
        std::cerr << "Error: Too many points in chunk: " << header.pointsInThisChunk << std::endl;
        return false;
    }

    // Calculate expected size
    size_t expectedSize = sizeof(LidarPacketHeader) + 
                         (header.pointsInThisChunk * sizeof(LidarPoint));
    
    if (size < expectedSize) {
        std::cerr << "Error: Packet size mismatch. Expected " << expectedSize 
                  << " bytes, got " << size << std::endl;
        return false;
    }

    // Parse points
    points.clear();
    points.reserve(header.pointsInThisChunk);

    const uint8_t* pointsData = data + sizeof(LidarPacketHeader);
    for (uint32_t i = 0; i < header.pointsInThisChunk; ++i) {
        LidarPoint point;
        std::memcpy(&point, pointsData + (i * sizeof(LidarPoint)), sizeof(LidarPoint));
        points.push_back(point);
    }

    return true;
}

bool PacketParser::parseTelem(const uint8_t* data, size_t size, VehicleTelem& telem) {
    if (!validateTelemPacket(size)) {
        return false;
    }

    std::memcpy(&telem, data, sizeof(VehicleTelem));
    return true;
}

bool PacketParser::validatePosePacket(size_t size) {
    if (size != sizeof(PosePacket)) {
        std::cerr << "Error: Invalid pose packet size. Expected " << sizeof(PosePacket)
                  << " bytes, got " << size << std::endl;
        return false;
    }
    return true;
}

bool PacketParser::validateLidarPacket(size_t size, uint32_t pointsInChunk) {
    size_t minSize = sizeof(LidarPacketHeader);
    size_t maxSize = sizeof(LidarPacketHeader) + (MAX_LIDAR_POINTS_PER_PACKET * sizeof(LidarPoint));
    
    if (size < minSize || size > maxSize) {
        return false;
    }

    size_t expectedSize = sizeof(LidarPacketHeader) + (pointsInChunk * sizeof(LidarPoint));
    return size >= expectedSize;
}

bool PacketParser::validateTelemPacket(size_t size) {
    if (size != sizeof(VehicleTelem)) {
        std::cerr << "Error: Invalid telem packet size. Expected " << sizeof(VehicleTelem)
                  << " bytes, got " << size << std::endl;
        return false;
    }
    return true;
}

PacketType PacketParser::detectPacketType(size_t size) {
    if (size == sizeof(PosePacket)) {
        return PacketType::POSE;
    } else if (size == sizeof(VehicleTelem)) {
        return PacketType::TELEM;
    } else if (size >= sizeof(LidarPacketHeader)) {
        return PacketType::LIDAR;
    }
    return PacketType::UNKNOWN;
}

