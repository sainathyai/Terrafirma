#ifndef POINT_CLOUD_RENDERER_H
#define POINT_CLOUD_RENDERER_H

#include "../data/point_cloud.h"
#include "shader.h"
#include "renderer.h"
#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <map>

class PointCloudRenderer {
public:
    PointCloudRenderer();
    ~PointCloudRenderer();

    // Initialize renderer with GPU capabilities
    bool initialize(const GPUCapabilities* capabilities = nullptr);

    // Update point cloud for a rover
    void updatePointCloud(int roverID, const PointCloud& cloud);

    // Render all point clouds (supports indirect rendering if available)
    void render(const glm::mat4& view, const glm::mat4& projection);

    // Clear point clouds
    void clear();
    
    // Get bounding box of all point clouds
    void getBounds(glm::vec3& minBounds, glm::vec3& maxBounds) const;
    
    // Get point cloud data for a rover (for data streaming)
    std::vector<glm::vec3> getPointCloud(int roverID) const;
    
    // Get all point clouds (for data streaming)
    std::map<int, std::vector<glm::vec3>> getAllPointClouds() const;
    
    // Point size control
    void setPointSize(float size) { pointSize_ = size; }
    float getPointSize() const { return pointSize_; }

private:
    struct PointCloudData {
        unsigned int VAO;
        unsigned int VBO;
        size_t pointCount;
        size_t bufferSize;  // Allocated buffer size
        bool needsUpdate;
        std::vector<glm::vec3> points;
        
        // Persistent buffer support
        bool usePersistentMapping;
        void* mappedPtr;  // Mapped pointer for persistent buffers
        void* syncFence;  // GLsync fence for synchronization (cast to void* for storage)
        
        PointCloudData() : VAO(0), VBO(0), pointCount(0), bufferSize(0),
                          needsUpdate(false), usePersistentMapping(false),
                          mappedPtr(nullptr), syncFence(nullptr) {}
    };

    std::unique_ptr<Shader> shader_;
    std::map<int, PointCloudData> pointClouds_; // roverID -> data
    
    // Colors for each rover
    std::vector<glm::vec3> roverColors_;
    
    // GPU capabilities
    GPUCapabilities capabilities_;
    bool usePersistentBuffers_;
    bool useIndirectRendering_;
    
    // Point rendering settings
    float pointSize_;
    
    // Indirect rendering support
    unsigned int indirectBuffer_;
    bool indirectBufferInitialized_;
    
    // Maximum buffer size for persistent buffers (10M points = ~120MB)
    static constexpr size_t MAX_BUFFER_SIZE = 10 * 1024 * 1024 * sizeof(glm::vec3);
    
    void createShader();
    void updateVBO(int roverID);
    void updateVBOStandard(int roverID, PointCloudData& data);
    void updateVBOPersistent(int roverID, PointCloudData& data);
    void initializePersistentBuffer(PointCloudData& data, size_t requiredSize);
    void waitForFence(void* fence);
    void renderStandard(const glm::mat4& view, const glm::mat4& projection);
    void renderIndirect(const glm::mat4& view, const glm::mat4& projection);
    glm::vec3 getRoverColor(int roverID) const;
};

#endif // POINT_CLOUD_RENDERER_H

