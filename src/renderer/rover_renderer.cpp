#include "rover_renderer.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

RoverRenderer::RoverRenderer() : VAO_(0), VBO_(0), EBO_(0) {
    // Define colors for 5 rovers
    roverColors_ = {
        glm::vec3(1.0f, 0.0f, 0.0f),  // Red
        glm::vec3(0.0f, 1.0f, 0.0f),  // Green
        glm::vec3(0.0f, 0.0f, 1.0f),  // Blue
        glm::vec3(1.0f, 1.0f, 0.0f),  // Yellow
        glm::vec3(1.0f, 0.0f, 1.0f)   // Magenta
    };
}

RoverRenderer::~RoverRenderer() {
    if (VAO_ != 0) {
        glDeleteVertexArrays(1, &VAO_);
    }
    if (VBO_ != 0) {
        glDeleteBuffers(1, &VBO_);
    }
    if (EBO_ != 0) {
        glDeleteBuffers(1, &EBO_);
    }
}

bool RoverRenderer::initialize() {
    // Create shader
    shader_ = std::make_unique<Shader>();
    
    // Simple shader source (can be loaded from files later)
    const char* vertexShaderSource = R"(
        #version 450 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        void main() {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 450 core
        out vec4 FragColor;
        uniform vec3 color;
        void main() {
            FragColor = vec4(color, 1.0);
        }
    )";
    
    if (!shader_->loadFromSource(vertexShaderSource, fragmentShaderSource)) {
        std::cerr << "Error: Failed to create rover shader" << std::endl;
        return false;
    }
    
    createRoverModel();
    return true;
}

void RoverRenderer::createRoverModel() {
    // Simple box model (1x1x1 unit cube)
    float vertices[] = {
        // Front face
        -0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,
        // Back face
        -0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f
    };
    
    unsigned int indices[] = {
        // Front
        0, 1, 2,  2, 3, 0,
        // Back
        4, 5, 6,  6, 7, 4,
        // Left
        0, 3, 7,  7, 4, 0,
        // Right
        1, 2, 6,  6, 5, 1,
        // Top
        3, 2, 6,  6, 7, 3,
        // Bottom
        0, 1, 5,  5, 4, 0
    };
    
    glGenVertexArrays(1, &VAO_);
    glGenBuffers(1, &VBO_);
    glGenBuffers(1, &EBO_);
    
    glBindVertexArray(VAO_);
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
}

void RoverRenderer::render(const std::vector<RoverState>& rovers,
                          const glm::mat4& view, const glm::mat4& projection) {
    if (!shader_ || VAO_ == 0) {
        return;
    }
    
    shader_->use();
    shader_->setMat4("view", view);
    shader_->setMat4("projection", projection);
    
    glBindVertexArray(VAO_);
    
    for (const auto& rover : rovers) {
        if (!rover.isValid) {
            continue;
        }
        
        glm::mat4 model = getModelMatrix(rover);
        shader_->setMat4("model", model);
        shader_->setVec3("color", getRoverColor(rover.roverID));
        
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    }
    
    glBindVertexArray(0);
}

glm::mat4 RoverRenderer::getModelMatrix(const RoverState& state) const {
    glm::mat4 model = glm::mat4(1.0f);
    
    // Translate to position, offset Y up so rover sits on top of ground
    glm::vec3 pos = state.position;
    pos.y += 2.0f;  // Lift rover above ground
    model = glm::translate(model, pos);
    
    // Rotate (convert degrees to radians)
    model = glm::rotate(model, glm::radians(state.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f)); // Yaw
    model = glm::rotate(model, glm::radians(state.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f)); // Pitch
    model = glm::rotate(model, glm::radians(state.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f)); // Roll
    
    // Scale (rover size) - make large enough to be visible from distance
    model = glm::scale(model, glm::vec3(8.0f, 4.0f, 6.0f)); // Larger rover for visibility
    
    return model;
}

glm::vec3 RoverRenderer::getRoverColor(int roverID) const {
    if (roverID >= 1 && roverID <= static_cast<int>(roverColors_.size())) {
        return roverColors_[roverID - 1];
    }
    return glm::vec3(1.0f, 1.0f, 1.0f); // White default
}

void RoverRenderer::updateRoverModel(int roverID, const RoverState& state) {
    // Can be used to update per-rover models if needed
}

