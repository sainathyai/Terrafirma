#include "chunk_reassembler.h"
#include <algorithm>
#include <iostream>

ChunkReassembler::ChunkReassembler() {
}

ChunkReassembler::~ChunkReassembler() {
}

bool ChunkReassembler::addChunk(int roverID, const LidarPacketHeader& header,
                               const std::vector<LidarPoint>& points) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Find or create buffer for this timestamp
    auto& roverBuffers = buffers_[roverID];
    auto it = roverBuffers.find(header.timestamp);
    
    if (it == roverBuffers.end()) {
        ChunkBuffer buffer;
        buffer.timestamp = header.timestamp;
        buffer.totalChunks = header.totalChunks;
        buffer.roverID = roverID;
        buffer.receivedTime = std::chrono::steady_clock::now();
        roverBuffers[header.timestamp] = buffer;
        it = roverBuffers.find(header.timestamp);
    }

    ChunkBuffer& buffer = it->second;
    
    // Validate chunk index
    if (header.chunkIndex >= header.totalChunks) {
        std::cerr << "Error: Invalid chunk index " << header.chunkIndex 
                  << " (total: " << header.totalChunks << ")" << std::endl;
        return false;
    }

    // Store chunk
    buffer.chunks[header.chunkIndex] = points;

    return true;
}

bool ChunkReassembler::isComplete(int roverID, double timestamp) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto roverIt = buffers_.find(roverID);
    if (roverIt == buffers_.end()) {
        return false;
    }

    auto bufferIt = roverIt->second.find(timestamp);
    if (bufferIt == roverIt->second.end()) {
        return false;
    }

    const ChunkBuffer& buffer = bufferIt->second;
    return buffer.chunks.size() == buffer.totalChunks;
}

std::vector<LidarPoint> ChunkReassembler::getCompleteCloud(int roverID, double timestamp) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<LidarPoint> result;

    auto roverIt = buffers_.find(roverID);
    if (roverIt == buffers_.end()) {
        return result;
    }

    auto bufferIt = roverIt->second.find(timestamp);
    if (bufferIt == roverIt->second.end()) {
        return result;
    }

    ChunkBuffer& buffer = bufferIt->second;

    // Check if complete
    if (buffer.chunks.size() != buffer.totalChunks) {
        return result;
    }

    // Reassemble points in order
    for (uint32_t i = 0; i < buffer.totalChunks; ++i) {
        auto chunkIt = buffer.chunks.find(i);
        if (chunkIt != buffer.chunks.end()) {
            result.insert(result.end(), chunkIt->second.begin(), chunkIt->second.end());
        }
    }

    // Remove buffer after reassembly
    roverIt->second.erase(bufferIt);
    if (roverIt->second.empty()) {
        buffers_.erase(roverIt);
    }

    return result;
}

void ChunkReassembler::cleanupOldChunks(double timeoutSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto now = std::chrono::steady_clock::now();
    auto timeout = std::chrono::duration<double>(timeoutSeconds);

    for (auto roverIt = buffers_.begin(); roverIt != buffers_.end();) {
        auto& timestampMap = roverIt->second;
        for (auto bufferIt = timestampMap.begin(); bufferIt != timestampMap.end();) {
            auto elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
                now - bufferIt->second.receivedTime);
            
            if (elapsed > timeout) {
                bufferIt = timestampMap.erase(bufferIt);
            } else {
                ++bufferIt;
            }
        }

        if (timestampMap.empty()) {
            roverIt = buffers_.erase(roverIt);
        } else {
            ++roverIt;
        }
    }
}

std::string ChunkReassembler::getKey(int roverID, double timestamp) const {
    return std::to_string(roverID) + "_" + std::to_string(timestamp);
}

