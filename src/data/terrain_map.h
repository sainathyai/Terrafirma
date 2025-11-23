#ifndef TERRAIN_MAP_H
#define TERRAIN_MAP_H

#include <glm/glm.hpp>
#include <vector>
#include <map>
#include <mutex>
#include <limits>

class TerrainMap {
public:
    TerrainMap();
    ~TerrainMap();

    // Add point to terrain
    void addPoint(const glm::vec3& point);

    // Add multiple points
    void addPoints(const std::vector<glm::vec3>& points);

    // Generate mesh from accumulated points
    void generateMesh();

    // Get mesh data
    const std::vector<glm::vec3>& getVertices() const { return vertices_; }
    const std::vector<glm::uvec3>& getTriangles() const { return triangles_; }
    const std::vector<glm::vec3>& getNormals() const { return normals_; }

    // Clear terrain
    void clear();

    // Check if mesh needs update
    bool needsUpdate() const { return needsUpdate_; }
    void setNeedsUpdate(bool update) { needsUpdate_ = update; }

    // Get statistics
    size_t getPointCount() const { return accumulatedPoints_.size(); }
    size_t getVertexCount() const { return vertices_.size(); }
    size_t getTriangleCount() const { return triangles_.size(); }

private:
    // Grid-based terrain storage
    struct GridCell {
        std::vector<glm::vec3> points;
        float minHeight;
        float maxHeight;
        float avgHeight;
    };

    static constexpr float GRID_RESOLUTION = 1.0f; // 1 unit per cell
    static constexpr int MAX_GRID_SIZE = 1000; // Max grid dimensions

    std::map<std::pair<int, int>, GridCell> grid_;
    std::vector<glm::vec3> accumulatedPoints_;
    
    // Mesh data
    std::vector<glm::vec3> vertices_;
    std::vector<glm::uvec3> triangles_;
    std::vector<glm::vec3> normals_;
    
    mutable std::mutex mutex_;
    bool needsUpdate_;

    // Helper functions
    std::pair<int, int> worldToGrid(const glm::vec3& point) const;
    glm::vec3 gridToWorld(int gridX, int gridY, float height) const;
    void buildMeshFromGrid();
    glm::vec3 calculateNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const;
};

#endif // TERRAIN_MAP_H

