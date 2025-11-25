#include "grid_renderer.h"
#include <iostream>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

GridRenderer::GridRenderer() {
}

GridRenderer::~GridRenderer() {
    if (VAO_ != 0) {
        glDeleteVertexArrays(1, &VAO_);
    }
    if (VBO_ != 0) {
        glDeleteBuffers(1, &VBO_);
    }
}

bool GridRenderer::initialize() {
    createShader();
    
    glGenVertexArrays(1, &VAO_);
    glGenBuffers(1, &VBO_);
    
    regenerateGrid();
    
    return shader_ != nullptr;
}

void GridRenderer::createShader() {
    shader_ = std::make_unique<Shader>();
    
    const char* vertexShaderSource = R"(
        #version 450 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec4 aColor;
        
        uniform mat4 view;
        uniform mat4 projection;
        
        out vec4 fragColor;
        
        void main() {
            gl_Position = projection * view * vec4(aPos, 1.0);
            fragColor = aColor;
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 450 core
        in vec4 fragColor;
        out vec4 FragColor;
        
        void main() {
            FragColor = fragColor;
        }
    )";
    
    if (!shader_->loadFromSource(vertexShaderSource, fragmentShaderSource)) {
        std::cerr << "Error: Failed to create grid shader" << std::endl;
        shader_.reset();
    }
}

void GridRenderer::addGridPlane(std::vector<float>& vertices, int axis1, int axis2, int fixedAxis, 
                                 float fixedValue, const glm::vec3& color, float alpha) {
    float halfSize = size_ / 2.0f;
    float step = size_ / static_cast<float>(divisions_);
    
    for (int i = 0; i <= divisions_; ++i) {
        float pos = -halfSize + i * step;
        bool isCenter = (i == divisions_ / 2);
        bool isEdge = (i == 0 || i == divisions_);
        
        // Brighter color for center and edge lines
        float colorMult = isCenter ? 1.5f : (isEdge ? 1.2f : 1.0f);
        float lineAlpha = isCenter ? alpha * 1.2f : alpha;
        
        glm::vec3 lineColor = color * colorMult;
        
        // Line along axis1
        glm::vec3 start(0.0f), end(0.0f);
        start[axis1] = -halfSize;
        start[axis2] = pos;
        start[fixedAxis] = fixedValue;
        end[axis1] = halfSize;
        end[axis2] = pos;
        end[fixedAxis] = fixedValue;
        
        vertices.push_back(start.x); vertices.push_back(start.y); vertices.push_back(start.z);
        vertices.push_back(lineColor.r); vertices.push_back(lineColor.g); vertices.push_back(lineColor.b); vertices.push_back(lineAlpha);
        vertices.push_back(end.x); vertices.push_back(end.y); vertices.push_back(end.z);
        vertices.push_back(lineColor.r); vertices.push_back(lineColor.g); vertices.push_back(lineColor.b); vertices.push_back(lineAlpha);
        
        // Line along axis2
        start = glm::vec3(0.0f);
        end = glm::vec3(0.0f);
        start[axis1] = pos;
        start[axis2] = -halfSize;
        start[fixedAxis] = fixedValue;
        end[axis1] = pos;
        end[axis2] = halfSize;
        end[fixedAxis] = fixedValue;
        
        vertices.push_back(start.x); vertices.push_back(start.y); vertices.push_back(start.z);
        vertices.push_back(lineColor.r); vertices.push_back(lineColor.g); vertices.push_back(lineColor.b); vertices.push_back(lineAlpha);
        vertices.push_back(end.x); vertices.push_back(end.y); vertices.push_back(end.z);
        vertices.push_back(lineColor.r); vertices.push_back(lineColor.g); vertices.push_back(lineColor.b); vertices.push_back(lineAlpha);
    }
}

void GridRenderer::regenerateGrid() {
    std::vector<float> vertices;
    
    float halfSize = size_ / 2.0f;
    
    // Ground plane (XZ) at Y=0
    addGridPlane(vertices, 0, 2, 1, 0.0f, xzColor_, 0.6f);
    
    // Back plane (XY) at Z=-halfSize
    addGridPlane(vertices, 0, 1, 2, -halfSize, xyColor_, 0.4f);
    
    // Side plane (YZ) at X=-halfSize
    addGridPlane(vertices, 1, 2, 0, -halfSize, yzColor_, 0.4f);
    
    // Add colored axis lines (thicker visually by drawing twice offset slightly)
    // X axis (red)
    vertices.push_back(-halfSize); vertices.push_back(0.0f); vertices.push_back(0.0f);
    vertices.push_back(axisXColor_.r); vertices.push_back(axisXColor_.g); vertices.push_back(axisXColor_.b); vertices.push_back(1.0f);
    vertices.push_back(halfSize); vertices.push_back(0.0f); vertices.push_back(0.0f);
    vertices.push_back(axisXColor_.r); vertices.push_back(axisXColor_.g); vertices.push_back(axisXColor_.b); vertices.push_back(1.0f);
    
    // Y axis (green)
    vertices.push_back(0.0f); vertices.push_back(-halfSize); vertices.push_back(0.0f);
    vertices.push_back(axisYColor_.r); vertices.push_back(axisYColor_.g); vertices.push_back(axisYColor_.b); vertices.push_back(1.0f);
    vertices.push_back(0.0f); vertices.push_back(halfSize); vertices.push_back(0.0f);
    vertices.push_back(axisYColor_.r); vertices.push_back(axisYColor_.g); vertices.push_back(axisYColor_.b); vertices.push_back(1.0f);
    
    // Z axis (blue)
    vertices.push_back(0.0f); vertices.push_back(0.0f); vertices.push_back(-halfSize);
    vertices.push_back(axisZColor_.r); vertices.push_back(axisZColor_.g); vertices.push_back(axisZColor_.b); vertices.push_back(1.0f);
    vertices.push_back(0.0f); vertices.push_back(0.0f); vertices.push_back(halfSize);
    vertices.push_back(axisZColor_.r); vertices.push_back(axisZColor_.g); vertices.push_back(axisZColor_.b); vertices.push_back(1.0f);
    
    // Calculate line count: 3 planes * (divisions+1) * 4 vertices + 3 axis lines * 2 vertices
    lineCount_ = 3 * (divisions_ + 1) * 4 + 6;
    
    glBindVertexArray(VAO_);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    // Position attribute (3 floats)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Color attribute (4 floats - RGBA)
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void GridRenderer::render(const glm::mat4& view, const glm::mat4& projection) {
    if (!shader_ || !visible_ || VAO_ == 0) {
        return;
    }
    
    shader_->use();
    shader_->setMat4("view", view);
    shader_->setMat4("projection", projection);
    
    // Enable blending for semi-transparent grid
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw lines with depth test but allow some transparency overlap
    glDepthMask(GL_FALSE);
    
    glBindVertexArray(VAO_);
    glDrawArrays(GL_LINES, 0, lineCount_);
    glBindVertexArray(0);
    
    glDepthMask(GL_TRUE);
}
