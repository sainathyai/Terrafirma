#ifndef TERRAIN_RENDERER_H
#define TERRAIN_RENDERER_H

#include "../data/terrain_map.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <memory>

class TerrainRenderer {
public:
    TerrainRenderer();
    ~TerrainRenderer();

    // Initialize renderer
    bool initialize();

    // Update terrain mesh
    void updateTerrain(const TerrainMap& terrainMap);

    // Render terrain
    void render(const glm::mat4& view, const glm::mat4& projection);

    // Set rendering mode
    void setWireframe(bool wireframe) { wireframe_ = wireframe; }
    bool isWireframe() const { return wireframe_; }

private:
    std::unique_ptr<Shader> shader_;
    
    unsigned int VAO_;
    unsigned int VBO_;
    unsigned int EBO_;
    unsigned int normalVBO_;
    
    size_t triangleCount_;
    bool needsUpdate_;
    bool wireframe_;
    
    void createShader();
    void updateBuffers(const TerrainMap& terrainMap);
    glm::vec3 heightToColor(float height) const;
};

#endif // TERRAIN_RENDERER_H

