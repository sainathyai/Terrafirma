#include "renderer.h"
#ifdef USE_GLAD
#include <glad/glad.h>
#else
// Use GLFW's OpenGL loader
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <gl/GL.h>
#endif
#include <iostream>

Renderer::Renderer() : window_(nullptr), initialized_(false) {
}

Renderer::~Renderer() {
}

bool Renderer::initialize(GLFWwindow* window) {
    window_ = window;
    glfwMakeContextCurrent(window);

    // Initialize OpenGL loader
#ifdef USE_GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Error: Failed to initialize GLAD" << std::endl;
        return false;
    }
#else
    // GLFW already provides OpenGL context, just check version
    int major, minor;
    glfwGetVersion(&major, &minor, nullptr);
    std::cout << "Using GLFW OpenGL loader (GLFW " << major << "." << minor << ")" << std::endl;
#endif

    // OpenGL settings
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Viewport
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;

    initialized_ = true;
    return true;
}

void Renderer::beginFrame() {
    if (!initialized_ || !window_) {
        return;
    }

    glfwMakeContextCurrent(window_);
    checkGLErrors("beginFrame");
}

void Renderer::endFrame() {
    if (!window_) {
        return;
    }

    glfwSwapBuffers(window_);
    checkGLErrors("endFrame");
}

void Renderer::clear(const float r, const float g, const float b, const float a) {
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::checkGLErrors(const char* location) {
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "OpenGL Error";
        if (location) {
            std::cerr << " at " << location;
        }
        std::cerr << ": " << error << std::endl;
    }
}

