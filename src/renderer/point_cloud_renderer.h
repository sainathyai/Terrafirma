#ifndef POINT_CLOUD_RENDERER_H
#define POINT_CLOUD_RENDERER_H

#include "../data/point_cloud.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <map>

class PointCloudRenderer {
public:
    PointCloudRenderer();
    ~PointCloudRenderer();

    // Initialize renderer
    bool initialize();

    // Update point cloud for a rover
    void updatePointCloud(int roverID, const PointCloud& cloud);

    // Render all point clouds
    void render(const glm::mat4& view, const glm::mat4& projection);

    // Clear point clouds
    void clear();

private:
    struct PointCloudData {
        unsigned int VAO;
        unsigned int VBO;
        size_t pointCount;
        bool needsUpdate;
        std::vector<glm::vec3> points;
    };

    std::unique_ptr<Shader> shader_;
    std::map<int, PointCloudData> pointClouds_; // roverID -> data
    
    // Colors for each rover
    std::vector<glm::vec3> roverColors_;
    
    void createShader();
    void updateVBO(int roverID);
    glm::vec3 getRoverColor(int roverID) const;
};

#endif // POINT_CLOUD_RENDERER_H

