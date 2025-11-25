#include "terrain_map.h"
#include <algorithm>
#include <cmath>

TerrainMap::TerrainMap() : needsUpdate_(false) {
}

TerrainMap::~TerrainMap() {
}

void TerrainMap::addPoint(const glm::vec3& point) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Invert Y coordinate - LiDAR data has Y pointing down, OpenGL has Y pointing up
    glm::vec3 correctedPoint = point;
    correctedPoint.y = -point.y;
    
    accumulatedPoints_.push_back(correctedPoint);
    
    // Add to grid
    auto gridPos = worldToGrid(correctedPoint);
    auto& cell = grid_[gridPos];
    cell.points.push_back(correctedPoint);
    
    // Update cell statistics
    if (cell.points.size() == 1) {
        cell.minHeight = correctedPoint.y;
        cell.maxHeight = correctedPoint.y;
        cell.avgHeight = correctedPoint.y;
    } else {
        cell.minHeight = std::min(cell.minHeight, correctedPoint.y);
        cell.maxHeight = std::max(cell.maxHeight, correctedPoint.y);
        
        // Recalculate average
        float sum = 0.0f;
        for (const auto& p : cell.points) {
            sum += p.y;
        }
        cell.avgHeight = sum / cell.points.size();
    }
    
    needsUpdate_ = true;
}

void TerrainMap::addPoints(const std::vector<glm::vec3>& points) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& point : points) {
        // Invert Y coordinate - LiDAR data has Y pointing down, OpenGL has Y pointing up
        glm::vec3 correctedPoint = point;
        correctedPoint.y = -point.y;
        
        accumulatedPoints_.push_back(correctedPoint);
        
        auto gridPos = worldToGrid(correctedPoint);
        auto& cell = grid_[gridPos];
        cell.points.push_back(correctedPoint);
        
        if (cell.points.size() == 1) {
            cell.minHeight = correctedPoint.y;
            cell.maxHeight = correctedPoint.y;
            cell.avgHeight = correctedPoint.y;
        } else {
            cell.minHeight = std::min(cell.minHeight, correctedPoint.y);
            cell.maxHeight = std::max(cell.maxHeight, correctedPoint.y);
            
            float sum = 0.0f;
            for (const auto& p : cell.points) {
                sum += p.y;
            }
            cell.avgHeight = sum / cell.points.size();
        }
    }
    needsUpdate_ = true;
}

void TerrainMap::generateMesh() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (grid_.empty()) {
        vertices_.clear();
        triangles_.clear();
        normals_.clear();
        return;
    }
    
    buildMeshFromGrid();
    needsUpdate_ = false;
}

void TerrainMap::buildMeshFromGrid() {
    vertices_.clear();
    triangles_.clear();
    normals_.clear();
    
    // Find grid bounds
    int minX = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int minZ = std::numeric_limits<int>::max();
    int maxZ = std::numeric_limits<int>::min();
    
    for (const auto& [pos, cell] : grid_) {
        minX = std::min(minX, pos.first);
        maxX = std::max(maxX, pos.first);
        minZ = std::min(minZ, pos.second);
        maxZ = std::max(maxZ, pos.second);
    }
    
    // Create vertices from grid
    std::map<std::pair<int, int>, size_t> vertexIndices;
    
    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            auto it = grid_.find({x, z});
            if (it != grid_.end()) {
                glm::vec3 vertex = gridToWorld(x, z, it->second.avgHeight);
                size_t index = vertices_.size();
                vertices_.push_back(vertex);
                vertexIndices[{x, z}] = index;
            }
        }
    }
    
    // Create triangles
    for (int z = minZ; z < maxZ; ++z) {
        for (int x = minX; x < maxX; ++x) {
            auto v0 = vertexIndices.find({x, z});
            auto v1 = vertexIndices.find({x + 1, z});
            auto v2 = vertexIndices.find({x, z + 1});
            auto v3 = vertexIndices.find({x + 1, z + 1});
            
            if (v0 != vertexIndices.end() && v1 != vertexIndices.end() && 
                v2 != vertexIndices.end() && v3 != vertexIndices.end()) {
                // Two triangles per quad - CCW winding for upward-facing normals
                triangles_.emplace_back(v0->second, v2->second, v1->second);
                triangles_.emplace_back(v1->second, v2->second, v3->second);
            }
        }
    }
    
    // Calculate normals
    normals_.resize(vertices_.size(), glm::vec3(0.0f));
    
    for (const auto& tri : triangles_) {
        glm::vec3 v0 = vertices_[tri.x];
        glm::vec3 v1 = vertices_[tri.y];
        glm::vec3 v2 = vertices_[tri.z];
        
        glm::vec3 normal = calculateNormal(v0, v1, v2);
        
        normals_[tri.x] += normal;
        normals_[tri.y] += normal;
        normals_[tri.z] += normal;
    }
    
    // Normalize normals
    for (auto& normal : normals_) {
        if (glm::length(normal) > 0.0f) {
            normal = glm::normalize(normal);
        } else {
            normal = glm::vec3(0.0f, 1.0f, 0.0f); // Default up
        }
    }
}

std::pair<int, int> TerrainMap::worldToGrid(const glm::vec3& point) const {
    int gridX = static_cast<int>(std::floor(point.x / GRID_RESOLUTION));
    int gridZ = static_cast<int>(std::floor(point.z / GRID_RESOLUTION));
    return {gridX, gridZ};
}

glm::vec3 TerrainMap::gridToWorld(int gridX, int gridZ, float height) const {
    return glm::vec3(
        gridX * GRID_RESOLUTION + GRID_RESOLUTION * 0.5f,
        height,
        gridZ * GRID_RESOLUTION + GRID_RESOLUTION * 0.5f
    );
}

glm::vec3 TerrainMap::calculateNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const {
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;
    return glm::normalize(glm::cross(edge1, edge2));
}

void TerrainMap::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    grid_.clear();
    accumulatedPoints_.clear();
    vertices_.clear();
    triangles_.clear();
    normals_.clear();
    needsUpdate_ = false;
}

