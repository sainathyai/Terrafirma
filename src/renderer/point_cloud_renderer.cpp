#include "point_cloud_renderer.h"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <glm/gtc/type_ptr.hpp>

PointCloudRenderer::PointCloudRenderer() 
    : usePersistentBuffers_(false), useIndirectRendering_(false),
      indirectBuffer_(0), indirectBufferInitialized_(false), pointSize_(6.0f) {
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
        if (data.usePersistentMapping && data.mappedPtr) {
            glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
            glUnmapBuffer(GL_ARRAY_BUFFER);
            if (data.syncFence) {
                glDeleteSync(static_cast<GLsync>(data.syncFence));
            }
        }
        if (data.VAO != 0) {
            glDeleteVertexArrays(1, &data.VAO);
        }
        if (data.VBO != 0) {
            glDeleteBuffers(1, &data.VBO);
        }
    }
    if (indirectBuffer_ != 0) {
        glDeleteBuffers(1, &indirectBuffer_);
    }
}

bool PointCloudRenderer::initialize(const GPUCapabilities* caps) {
    if (caps) {
        capabilities_ = *caps;
        usePersistentBuffers_ = caps->persistentMapping;
        useIndirectRendering_ = caps->indirectRendering && caps->multiDrawIndirect;
        
        if (usePersistentBuffers_) {
            std::cout << "PointCloudRenderer: Using persistent mapped buffers" << std::endl;
        }
        if (useIndirectRendering_) {
            std::cout << "PointCloudRenderer: Using indirect rendering" << std::endl;
            // Initialize indirect buffer
            glGenBuffers(1, &indirectBuffer_);
        }
    } else {
        // Default: no advanced features
        usePersistentBuffers_ = false;
        useIndirectRendering_ = false;
    }
    
    createShader();
    return shader_ != nullptr;
}

void PointCloudRenderer::createShader() {
    shader_ = std::make_unique<Shader>();
    
    const char* vertexShaderSource = R"(
        #version 450 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 view;
        uniform mat4 projection;
        uniform float pointSize;
        void main() {
            gl_Position = projection * view * vec4(aPos, 1.0);
            gl_PointSize = pointSize;
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 450 core
        out vec4 FragColor;
        uniform vec3 color;
        void main() {
            // Circular point shape
            vec2 coord = gl_PointCoord - vec2(0.5);
            if (length(coord) > 0.5) discard;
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
    
    if (data.usePersistentMapping && usePersistentBuffers_) {
        updateVBOPersistent(roverID, data);
    } else {
        updateVBOStandard(roverID, data);
    }
    
    data.needsUpdate = false;
}

void PointCloudRenderer::updateVBOStandard(int roverID, PointCloudData& data) {
    glBindVertexArray(data.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
    
    if (data.pointCount > 0) {
        size_t requiredSize = data.pointCount * sizeof(glm::vec3);
        
        // Use glBufferSubData if buffer is large enough, otherwise reallocate
        if (data.bufferSize >= requiredSize && data.bufferSize > 0) {
            glBufferSubData(GL_ARRAY_BUFFER, 0, requiredSize, data.points.data());
        } else {
            glBufferData(GL_ARRAY_BUFFER, requiredSize, data.points.data(), GL_DYNAMIC_DRAW);
            data.bufferSize = requiredSize;
        }
    }
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
}

void PointCloudRenderer::updateVBOPersistent(int roverID, PointCloudData& data) {
    size_t requiredSize = data.pointCount * sizeof(glm::vec3);
    
    // Initialize persistent buffer if needed
    if (!data.usePersistentMapping || data.bufferSize < requiredSize) {
        // Wait for any pending operations
        if (data.syncFence) {
            waitForFence(data.syncFence);
        }
        
        // Unmap old buffer if it exists
        if (data.mappedPtr) {
            glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
            glUnmapBuffer(GL_ARRAY_BUFFER);
        }
        
        // Initialize new persistent buffer
        initializePersistentBuffer(data, std::max(requiredSize, size_t(1024 * 1024))); // At least 1MB
    }
    
    // Wait for GPU to finish using the buffer
    if (data.syncFence != 0) {
        waitForFence(data.syncFence);
    }
    
    // Update data directly in mapped memory
    if (data.mappedPtr && data.pointCount > 0) {
        memcpy(data.mappedPtr, data.points.data(), requiredSize);
        
        // Flush the mapped range
        glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
        glFlushMappedBufferRange(GL_ARRAY_BUFFER, 0, requiredSize);
        
        // Create fence for synchronization
        if (data.syncFence) {
            glDeleteSync(static_cast<GLsync>(data.syncFence));
        }
        GLsync sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        data.syncFence = static_cast<void*>(sync);
    }
    
    glBindVertexArray(data.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void PointCloudRenderer::initializePersistentBuffer(PointCloudData& data, size_t size) {
    // Limit buffer size
    size = std::min(size, MAX_BUFFER_SIZE);
    
    if (data.VBO == 0) {
        glGenBuffers(1, &data.VBO);
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, data.VBO);
    
    // Create persistent buffer using glBufferStorage (OpenGL 4.4+)
    glBufferStorage(GL_ARRAY_BUFFER, size, nullptr,
                    GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_FLUSH_EXPLICIT_BIT);
    
    // Map the buffer
    data.mappedPtr = glMapBufferRange(GL_ARRAY_BUFFER, 0, size,
                                      GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | 
                                      GL_MAP_FLUSH_EXPLICIT_BIT);
    
    if (!data.mappedPtr) {
        std::cerr << "Warning: Failed to create persistent buffer, falling back to standard" << std::endl;
        data.usePersistentMapping = false;
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        return;
    }
    
    data.bufferSize = size;
    data.usePersistentMapping = true;
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void PointCloudRenderer::waitForFence(void* fence) {
    if (!fence) return;
    
    GLsync sync = static_cast<GLsync>(fence);
    GLenum result = glClientWaitSync(sync, GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000); // 1 second timeout
    
    if (result == GL_TIMEOUT_EXPIRED) {
        std::cerr << "Warning: Fence wait timeout" << std::endl;
    }
}

void PointCloudRenderer::render(const glm::mat4& view, const glm::mat4& projection) {
    if (!shader_) {
        return;
    }
    
    if (useIndirectRendering_ && pointClouds_.size() > 1) {
        renderIndirect(view, projection);
    } else {
        renderStandard(view, projection);
    }
}

void PointCloudRenderer::renderStandard(const glm::mat4& view, const glm::mat4& projection) {
    shader_->use();
    shader_->setMat4("view", view);
    shader_->setMat4("projection", projection);
    shader_->setFloat("pointSize", pointSize_);
    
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

void PointCloudRenderer::renderIndirect(const glm::mat4& view, const glm::mat4& projection) {
    // For now, fall back to standard rendering
    // TODO: Implement full indirect rendering with multi-draw
    renderStandard(view, projection);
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

void PointCloudRenderer::getBounds(glm::vec3& minBounds, glm::vec3& maxBounds) const {
    minBounds = glm::vec3(std::numeric_limits<float>::max());
    maxBounds = glm::vec3(std::numeric_limits<float>::lowest());
    
    bool hasPoints = false;
    for (const auto& [roverID, data] : pointClouds_) {
        if (data.pointCount == 0) {
            continue;
        }
        
        for (const auto& point : data.points) {
            minBounds.x = std::min(minBounds.x, point.x);
            minBounds.y = std::min(minBounds.y, point.y);
            minBounds.z = std::min(minBounds.z, point.z);
            maxBounds.x = std::max(maxBounds.x, point.x);
            maxBounds.y = std::max(maxBounds.y, point.y);
            maxBounds.z = std::max(maxBounds.z, point.z);
            hasPoints = true;
        }
    }
    
    // If no points, set default bounds
    if (!hasPoints) {
        minBounds = glm::vec3(-10.0f);
        maxBounds = glm::vec3(10.0f);
    }
}

std::vector<glm::vec3> PointCloudRenderer::getPointCloud(int roverID) const {
    auto it = pointClouds_.find(roverID);
    if (it != pointClouds_.end()) {
        return it->second.points;
    }
    return std::vector<glm::vec3>();
}

std::map<int, std::vector<glm::vec3>> PointCloudRenderer::getAllPointClouds() const {
    std::map<int, std::vector<glm::vec3>> result;
    for (const auto& [roverID, data] : pointClouds_) {
        if (data.pointCount > 0) {
            result[roverID] = data.points;
        }
    }
    return result;
}

