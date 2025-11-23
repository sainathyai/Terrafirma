#ifndef ROVER_RENDERER_H
#define ROVER_RENDERER_H

#include "../data/rover_state.h"
#include "shader.h"
#include <glm/glm.hpp>
#include <vector>
#include <memory>

class RoverRenderer {
public:
    RoverRenderer();
    ~RoverRenderer();

    // Initialize renderer
    bool initialize();

    // Render all rovers
    void render(const std::vector<RoverState>& rovers, 
                const glm::mat4& view, const glm::mat4& projection);

    // Update rover model (if needed)
    void updateRoverModel(int roverID, const RoverState& state);

private:
    std::unique_ptr<Shader> shader_;
    
    // Simple box model for rover
    unsigned int VAO_;
    unsigned int VBO_;
    unsigned int EBO_;
    
    // Colors for each rover
    std::vector<glm::vec3> roverColors_;
    
    void createRoverModel();
    glm::mat4 getModelMatrix(const RoverState& state) const;
    glm::vec3 getRoverColor(int roverID) const;
};

#endif // ROVER_RENDERER_H

