#ifndef COMPUTE_SHADER_H
#define COMPUTE_SHADER_H

// Prevent GLFW from including OpenGL
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#ifdef USE_GLAD
#include <glad/glad.h>
#endif

#include <string>
#include <memory>

class ComputeShader {
public:
    ComputeShader();
    ~ComputeShader();

    // Load compute shader from source
    bool loadFromSource(const std::string& source);

    // Use the compute shader
    void use() const;

    // Dispatch compute shader
    void dispatch(unsigned int numGroupsX, unsigned int numGroupsY = 1, unsigned int numGroupsZ = 1);

    // Wait for compute shader to complete
    void wait();

    // Set uniforms
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const float* value) const;

    // Get program ID
    unsigned int getID() const { return ID_; }

    bool isValid() const { return ID_ != 0; }

private:
    unsigned int ID_;
    bool checkCompileErrors(unsigned int shader, const std::string& type);
    std::string adjustShaderVersion(const std::string& source);
};

#endif // COMPUTE_SHADER_H

