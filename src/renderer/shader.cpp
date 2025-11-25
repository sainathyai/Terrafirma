#include "shader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <regex>
#include <cstring>
#include <cstdio>
#ifdef USE_GLAD
#include <glad/glad.h>
#endif

Shader::Shader() : ID_(0) {
}

std::string Shader::adjustShaderVersion(const std::string& source) {
    // Detect maximum GLSL version supported
    // Mesa software renderer (llvmpipe) supports up to 4.50
    // Hardware drivers typically support 4.60
    
    // Check if renderer is Mesa software
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    bool isMesaSoftware = renderer && (strstr(renderer, "llvmpipe") != nullptr || 
                                        strstr(renderer, "softpipe") != nullptr);
    
    // Get GLSL version
    int glslMajor = 0, glslMinor = 0;
    const char* glslVersion = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    if (glslVersion) {
        sscanf(glslVersion, "%d.%d", &glslMajor, &glslMinor);
    }
    
    // Determine target version
    int targetMajor = 4, targetMinor = 50; // Default to 4.50 for compatibility
    if (!isMesaSoftware && glslMajor >= 4 && glslMinor >= 60) {
        targetMajor = 4;
        targetMinor = 60; // Use 4.60 if hardware supports it
    } else if (glslMajor >= 4 && glslMinor >= 50) {
        targetMajor = 4;
        targetMinor = 50; // Use 4.50 for Mesa software
    } else {
        targetMajor = 3;
        targetMinor = 30; // Fallback to 3.30
    }
    
    // Replace version directive
    std::regex versionRegex(R"(#version\s+\d+\s+core)");
    std::ostringstream versionStr;
    versionStr << "#version " << targetMajor << targetMinor << " core";
    
    std::string adjusted = std::regex_replace(source, versionRegex, versionStr.str());
    
    return adjusted;
}

Shader::~Shader() {
    if (ID_ != 0) {
        glDeleteProgram(ID_);
    }
}

std::string Shader::readFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Failed to open file: " << filepath << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    std::string vertexCode = readFile(vertexPath);
    std::string fragmentCode = readFile(fragmentPath);
    return loadFromSource(vertexCode, fragmentCode);
}

bool Shader::loadFromSource(const std::string& vertexSource, const std::string& fragmentSource) {
    // Adjust shader versions to match supported GLSL version
    std::string adjustedVertex = adjustShaderVersion(vertexSource);
    std::string adjustedFragment = adjustShaderVersion(fragmentSource);
    
    const char* vShaderCode = adjustedVertex.c_str();
    const char* fShaderCode = adjustedFragment.c_str();

    // Vertex shader
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, nullptr);
    glCompileShader(vertex);
    if (!checkCompileErrors(vertex, "VERTEX")) {
        return false;
    }

    // Fragment shader
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, nullptr);
    glCompileShader(fragment);
    if (!checkCompileErrors(fragment, "FRAGMENT")) {
        glDeleteShader(vertex);
        return false;
    }

    // Shader program
    ID_ = glCreateProgram();
    glAttachShader(ID_, vertex);
    glAttachShader(ID_, fragment);
    glLinkProgram(ID_);
    if (!checkCompileErrors(ID_, "PROGRAM")) {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return false;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return true;
}

void Shader::use() const {
    glUseProgram(ID_);
}

void Shader::setBool(const std::string& name, bool value) const {
    glUniform1i(glGetUniformLocation(ID_, name.c_str()), static_cast<int>(value));
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(ID_, name.c_str()), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(glGetUniformLocation(ID_, name.c_str()), value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(ID_, name.c_str()), 1, &value[0]);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(glGetUniformLocation(ID_, name.c_str()), 1, GL_FALSE, &value[0][0]);
}

bool Shader::checkCompileErrors(unsigned int shader, const std::string& type) {
    int success;
    char infoLog[1024];
    
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
            std::cerr << "Error: Shader compilation failed (" << type << "):\n" << infoLog << std::endl;
            return false;
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, nullptr, infoLog);
            std::cerr << "Error: Shader program linking failed:\n" << infoLog << std::endl;
            return false;
        }
    }
    return true;
}

