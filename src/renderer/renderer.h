#ifndef RENDERER_H
#define RENDERER_H

#include <GLFW/glfw3.h>
#ifdef USE_GLAD
#include <glad/glad.h>
#else
#define GLFW_INCLUDE_NONE
#include <gl/GL.h>
#endif
#include <memory>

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

private:
    GLFWwindow* window_;
    bool initialized_;
};

#endif // RENDERER_H

