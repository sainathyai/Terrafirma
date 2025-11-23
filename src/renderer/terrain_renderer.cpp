#include "terrain_renderer.h"
#ifdef USE_GLAD
#include <glad/glad.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <gl/GL.h>
#endif
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>

TerrainRenderer::TerrainRenderer() 
    : VAO_(0), VBO_(0), EBO_(0), normalVBO_(0),
      triangleCount_(0), needsUpdate_(false), wireframe_(false) {
}

TerrainRenderer::~TerrainRenderer() {
    if (VAO_ != 0) {
        glDeleteVertexArrays(1, &VAO_);
    }
    if (VBO_ != 0) {
        glDeleteBuffers(1, &VBO_);
    }
    if (EBO_ != 0) {
        glDeleteBuffers(1, &EBO_);
    }
    if (normalVBO_ != 0) {
        glDeleteBuffers(1, &normalVBO_);
    }
}

bool TerrainRenderer::initialize() {
    createShader();
    
    glGenVertexArrays(1, &VAO_);
    glGenBuffers(1, &VBO_);
    glGenBuffers(1, &EBO_);
    glGenBuffers(1, &normalVBO_);
    
    return shader_ != nullptr;
}

void TerrainRenderer::createShader() {
    shader_ = std::make_unique<Shader>();
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        out vec3 FragPos;
        out vec3 Normal;
        void main() {
            FragPos = vec3(model * vec4(aPos, 1.0));
            Normal = mat3(transpose(inverse(model))) * aNormal;
            gl_Position = projection * view * vec4(FragPos, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        in vec3 FragPos;
        in vec3 Normal;
        out vec4 FragColor;
        uniform vec3 lightPos;
        uniform vec3 lightColor;
        uniform vec3 objectColor;
        void main() {
            // Ambient
            float ambientStrength = 0.3;
            vec3 ambient = ambientStrength * lightColor;
            
            // Diffuse
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(lightPos - FragPos);
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * lightColor;
            
            vec3 result = (ambient + diffuse) * objectColor;
            FragColor = vec4(result, 1.0);
        }
    )";
    
    if (!shader_->loadFromSource(vertexShaderSource, fragmentShaderSource)) {
        std::cerr << "Error: Failed to create terrain shader" << std::endl;
        shader_.reset();
    }
}

void TerrainRenderer::updateTerrain(const TerrainMap& terrainMap) {
    if (!terrainMap.needsUpdate()) {
        return;
    }
    
    updateBuffers(terrainMap);
    needsUpdate_ = false;
}

void TerrainRenderer::updateBuffers(const TerrainMap& terrainMap) {
    const auto& vertices = terrainMap.getVertices();
    const auto& triangles = terrainMap.getTriangles();
    const auto& normals = terrainMap.getNormals();
    
    triangleCount_ = triangles.size();
    
    if (vertices.empty() || triangles.empty()) {
        return;
    }
    
    glBindVertexArray(VAO_);
    
    // Vertices
    glBindBuffer(GL_ARRAY_BUFFER, VBO_);
    glBufferData(GL_ARRAY_BUFFER, 
                 vertices.size() * sizeof(glm::vec3),
                 vertices.data(), 
                 GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Normals
    if (!normals.empty() && normals.size() == vertices.size()) {
        glBindBuffer(GL_ARRAY_BUFFER, normalVBO_);
        glBufferData(GL_ARRAY_BUFFER,
                     normals.size() * sizeof(glm::vec3),
                     normals.data(),
                     GL_DYNAMIC_DRAW);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(1);
    }
    
    // Indices
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 triangles.size() * sizeof(glm::uvec3),
                 triangles.data(),
                 GL_DYNAMIC_DRAW);
    
    glBindVertexArray(0);
}

void TerrainRenderer::render(const glm::mat4& view, const glm::mat4& projection) {
    if (!shader_ || triangleCount_ == 0 || VAO_ == 0) {
        return;
    }
    
    shader_->use();
    
    glm::mat4 model = glm::mat4(1.0f);
    shader_->setMat4("model", model);
    shader_->setMat4("view", view);
    shader_->setMat4("projection", projection);
    
    // Simple lighting
    shader_->setVec3("lightPos", glm::vec3(50.0f, 100.0f, 50.0f));
    shader_->setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
    shader_->setVec3("objectColor", glm::vec3(0.5f, 0.7f, 0.5f)); // Green terrain
    
    if (wireframe_) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    glBindVertexArray(VAO_);
    glDrawElements(GL_TRIANGLES, 
                   static_cast<GLsizei>(triangleCount_ * 3),
                   GL_UNSIGNED_INT, 
                   0);
    glBindVertexArray(0);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

glm::vec3 TerrainRenderer::heightToColor(float height) const {
    // Simple height-based coloring
    float normalized = (height + 50.0f) / 100.0f; // Adjust based on expected height range
    normalized = std::clamp(normalized, 0.0f, 1.0f);
    
    // Green to brown gradient
    if (normalized < 0.5f) {
        return glm::vec3(0.0f, normalized * 2.0f, 0.0f); // Green
    } else {
        return glm::vec3(normalized, normalized * 0.8f, normalized * 0.6f); // Brown
    }
}

