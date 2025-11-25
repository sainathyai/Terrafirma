#ifndef SHADER_H
#define SHADER_H

// Prevent GLFW from including OpenGL
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#ifdef USE_GLAD
#include <glad/glad.h>
#endif

#include <string>
#include <glm/glm.hpp>

class Shader {
public:
    Shader();
    ~Shader();

    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
    bool loadFromSource(const std::string& vertexSource, const std::string& fragmentSource);

    void use() const;
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;

    unsigned int getID() const { return ID_; }

private:
    unsigned int ID_;
    bool checkCompileErrors(unsigned int shader, const std::string& type);
    std::string readFile(const std::string& filepath);
    std::string adjustShaderVersion(const std::string& source);
};

#endif // SHADER_H

