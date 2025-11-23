#include "point_cloud_renderer.h"
#ifdef USE_GLAD
#include <glad/glad.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <gl/GL.h>
#endif
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

PointCloudRenderer::PointCloudRenderer() {
    // Define colors for 5 rovers (matching rover renderer)
    roverColors_ = {
        glm::vec3(1.0f, 0.0f, 0.0f),  // Red
        glm::vec3(0.0f, 1.0f, 0.0f),  // Green
        glm::vec3(0.0f, 0.0f, 1.0f),  // Blue
        glm::vec3(1.0f, 1.0f, 0.0f),  // Yellow
        glm::vec3(1.0f, 0.0f, 1.0f)   // Magenta
    };
}

PointCloudRenderer::~PointCloudRenderer() {
    for (auto& [roverID, data] : pointClouds_) {
        if (data.VAO != 0) {
            glDeleteVertexArrays(1, &data.VAO);
        }
        if (data.VBO != 0) {
            glDeleteBuffers(1, &data.VBO);
        }
    }
}

bool PointCloudRenderer::initialize() {
    createShader();
    return shader_ != nullptr;
}

void PointCloudRenderer::createShader() {
    shader_ = std::make_unique<Shader>();
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 view;
        uniform mat4 projection;
        void main() {
            gl_Position = projection * view * vec4(aPos, 1.0);
            gl_PointSize = 2.0;
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        uniform vec3 color;
        void main() {
            FragColor = vec4(color, 1.0);
        }
    )";
    
    if (!shader_->loadFromSource(vertexShaderSource, fragmentShaderSource)) {
        std::cerr << "Error: Failed to create point cloud shader" << std::endl;
        shader_.reset();
    }
}

void PointCloudRenderer::updatePointCloud(int roverID, const PointCloud& cloud) {
    auto& data = pointClouds_[roverID];
    
    // Update points
    data.points = cloud.getPoints();
    data.pointCount = data.points.size();
    data.needsUpdate = true;
    
    // Create VAO/VBO if needed
    if (data.VAO == 0) {
        glGenVertexArrays(1, &data.VAO);
        glGenBuffers(1, &data.VBO);
    }
    
    updateVBO(roverID);
}

void PointCloudRenderer::updateVBO(int roverID) {
    auto it = pointClouds_.find(roverID);
    if (it == pointClouds_.end() || !it->second.needsUpdate) {
        return;
    }
    
    auto& data = it->second;
    
    glBindVertexArray(data.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
    
    if (data.pointCount > 0) {
        glBufferData(GL_ARRAY_BUFFER, 
                     data.pointCount * sizeof(glm::vec3),
                     data.points.data(), 
                     GL_DYNAMIC_DRAW);
    }
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    data.needsUpdate = false;
}

void PointCloudRenderer::render(const glm::mat4& view, const glm::mat4& projection) {
    if (!shader_) {
        return;
    }
    
    shader_->use();
    shader_->setMat4("view", view);
    shader_->setMat4("projection", projection);
    
    // Enable point rendering
    glEnable(GL_PROGRAM_POINT_SIZE);
    
    for (auto& [roverID, data] : pointClouds_) {
        if (data.pointCount == 0 || data.VAO == 0) {
            continue;
        }
        
        // Update if needed
        if (data.needsUpdate) {
            updateVBO(roverID);
        }
        
        shader_->setVec3("color", getRoverColor(roverID));
        
        glBindVertexArray(data.VAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(data.pointCount));
        glBindVertexArray(0);
    }
    
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void PointCloudRenderer::clear() {
    for (auto& [roverID, data] : pointClouds_) {
        data.points.clear();
        data.pointCount = 0;
        data.needsUpdate = true;
    }
}

glm::vec3 PointCloudRenderer::getRoverColor(int roverID) const {
    if (roverID >= 1 && roverID <= static_cast<int>(roverColors_.size())) {
        return roverColors_[roverID - 1];
    }
    return glm::vec3(1.0f, 1.0f, 1.0f); // White default
}

