#ifndef RENDERER_H
#define RENDERER_H

// IMPORTANT: Prevent GLFW from including OpenGL headers
// GLAD must be included BEFORE GLFW to avoid OpenGL header conflicts
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#ifdef USE_GLAD
#include <glad/glad.h>
#endif

#include <memory>

// GPU Capability Flags
struct GPUCapabilities {
    bool persistentMapping;      // GL_ARB_buffer_storage (OpenGL 4.4)
    bool indirectRendering;       // GL_ARB_draw_indirect (OpenGL 4.0)
    bool computeShaders;          // GL_ARB_compute_shader (OpenGL 4.3)
    bool shaderStorageBuffers;    // GL_ARB_shader_storage_buffer_object (OpenGL 4.3)
    bool multiDrawIndirect;        // GL_ARB_multi_draw_indirect (OpenGL 4.3)
    int majorVersion;
    int minorVersion;
    
    GPUCapabilities() : persistentMapping(false), indirectRendering(false),
                       computeShaders(false), shaderStorageBuffers(false),
                       multiDrawIndirect(false), majorVersion(0), minorVersion(0) {}
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    // Initialize OpenGL
    bool initialize(GLFWwindow* window);

    // Begin frame
    void beginFrame();

    // End frame
    void endFrame();

    // Clear screen
    void clear(const float r = 0.2f, const float g = 0.3f, const float b = 0.3f, const float a = 1.0f);

    // Check for OpenGL errors
    void checkGLErrors(const char* location = nullptr);

    // Get window
    GLFWwindow* getWindow() const { return window_; }

    // Get GPU capabilities
    const GPUCapabilities& getCapabilities() const { return capabilities_; }

private:
    GLFWwindow* window_;
    bool initialized_;
    GPUCapabilities capabilities_;
    
    void detectGPUCapabilities();
};

#endif // RENDERER_H

