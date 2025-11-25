#include "compute_shader.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <cstring>
#include <cstdio>
#ifdef USE_GLAD
#include <glad/glad.h>
#endif

ComputeShader::ComputeShader() : ID_(0) {
}

ComputeShader::~ComputeShader() {
    if (ID_ != 0) {
        glDeleteProgram(ID_);
    }
}

std::string ComputeShader::adjustShaderVersion(const std::string& source) {
    // Same logic as Shader::adjustShaderVersion
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    bool isMesaSoftware = renderer && (strstr(renderer, "llvmpipe") != nullptr || 
                                        strstr(renderer, "softpipe") != nullptr);
    
    int glslMajor = 0, glslMinor = 0;
    const char* glslVersion = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    if (glslVersion) {
        sscanf(glslVersion, "%d.%d", &glslMajor, &glslMinor);
    }
    
    int targetMajor = 4, targetMinor = 50;
    if (!isMesaSoftware && glslMajor >= 4 && glslMinor >= 60) {
        targetMajor = 4;
        targetMinor = 60;
    } else if (glslMajor >= 4 && glslMinor >= 50) {
        targetMajor = 4;
        targetMinor = 50;
    } else {
        targetMajor = 4;
        targetMinor = 30;
    }
    
    std::regex versionRegex(R"(#version\s+\d+\s+core)");
    std::ostringstream versionStr;
    versionStr << "#version " << targetMajor << targetMinor << " core";
    
    return std::regex_replace(source, versionRegex, versionStr.str());
}

bool ComputeShader::loadFromSource(const std::string& source) {
    std::string adjusted = adjustShaderVersion(source);
    const char* shaderCode = adjusted.c_str();

    // Create compute shader
    unsigned int compute = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(compute, 1, &shaderCode, nullptr);
    glCompileShader(compute);
    if (!checkCompileErrors(compute, "COMPUTE")) {
        return false;
    }

    // Create shader program
    ID_ = glCreateProgram();
    glAttachShader(ID_, compute);
    glLinkProgram(ID_);
    if (!checkCompileErrors(ID_, "PROGRAM")) {
        glDeleteShader(compute);
        return false;
    }

    glDeleteShader(compute);
    return true;
}

void ComputeShader::use() const {
    glUseProgram(ID_);
}

void ComputeShader::dispatch(unsigned int numGroupsX, unsigned int numGroupsY, unsigned int numGroupsZ) {
    glDispatchCompute(numGroupsX, numGroupsY, numGroupsZ);
}

void ComputeShader::wait() {
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void ComputeShader::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(ID_, name.c_str()), value);
}

void ComputeShader::setFloat(const std::string& name, float value) const {
    glUniform1f(glGetUniformLocation(ID_, name.c_str()), value);
}

void ComputeShader::setVec3(const std::string& name, const float* value) const {
    glUniform3fv(glGetUniformLocation(ID_, name.c_str()), 1, value);
}

bool ComputeShader::checkCompileErrors(unsigned int shader, const std::string& type) {
    int success;
    char infoLog[1024];
    
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
            std::cerr << "Error: Compute shader compilation failed (" << type << "):\n" << infoLog << std::endl;
            return false;
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, nullptr, infoLog);
            std::cerr << "Error: Compute shader program linking failed:\n" << infoLog << std::endl;
            return false;
        }
    }
    return true;
}

