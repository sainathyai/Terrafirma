#ifndef GRID_RENDERER_H
#define GRID_RENDERER_H

#include "shader.h"
#include "renderer.h"
#include <glm/glm.hpp>
#include <memory>
#include <vector>

// Renders a 3D reference grid (XZ ground, XY back, YZ side planes)
class GridRenderer {
public:
    GridRenderer();
    ~GridRenderer();

    bool initialize();
    void render(const glm::mat4& view, const glm::mat4& projection);

    // Configuration
    void setSize(float size) { size_ = size; regenerateGrid(); }
    void setDivisions(int divisions) { divisions_ = divisions; regenerateGrid(); }
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const { return visible_; }
    void toggleVisibility() { visible_ = !visible_; }

private:
    void createShader();
    void regenerateGrid();
    void addGridPlane(std::vector<float>& vertices, int axis1, int axis2, int fixedAxis, 
                      float fixedValue, const glm::vec3& color, float alpha);

    std::unique_ptr<Shader> shader_;
    unsigned int VAO_ = 0;
    unsigned int VBO_ = 0;
    
    float size_ = 2000.0f;        // Very large grid to fill entire view
    int divisions_ = 40;          // More divisions for detail
    bool visible_ = true;         // Visible by default (toggle with G key)
    
    // Colors for each plane
    glm::vec3 xzColor_ = glm::vec3(0.3f, 0.3f, 0.35f);   // Ground plane (XZ) - slight blue
    glm::vec3 xyColor_ = glm::vec3(0.35f, 0.3f, 0.3f);   // Back plane (XY) - slight red  
    glm::vec3 yzColor_ = glm::vec3(0.3f, 0.35f, 0.3f);   // Side plane (YZ) - slight green
    glm::vec3 axisXColor_ = glm::vec3(0.8f, 0.2f, 0.2f); // X axis - red
    glm::vec3 axisYColor_ = glm::vec3(0.2f, 0.8f, 0.2f); // Y axis - green
    glm::vec3 axisZColor_ = glm::vec3(0.2f, 0.2f, 0.8f); // Z axis - blue
    
    int lineCount_ = 0;
};

#endif // GRID_RENDERER_H


