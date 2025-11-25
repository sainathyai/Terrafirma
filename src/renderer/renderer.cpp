#include "renderer.h"
#include <iostream>
#include <cstring>
#include <cstdio>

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
    std::cout << "Using GLAD OpenGL loader" << std::endl;
#else
    // GLFW provides OpenGL context, but we need extension loading
    // For now, assume OpenGL functions are available
    std::cout << "Using GLFW OpenGL context (extensions may not be loaded)" << std::endl;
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

    // Detect GPU capabilities
    detectGPUCapabilities();

    initialized_ = true;
    return true;
}

void Renderer::detectGPUCapabilities() {
    // Get OpenGL version
    const char* versionStr = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if (versionStr) {
        sscanf(versionStr, "%d.%d", &capabilities_.majorVersion, &capabilities_.minorVersion);
    }

    // Check for extensions
    // Try modern way first (OpenGL 3.0+)
    GLint numExtensions = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);
    if (numExtensions > 0) {
        // Modern extension query
        for (GLint i = 0; i < numExtensions; ++i) {
#ifdef USE_GLAD
            const char* ext = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, i));
#else
            // Fallback if glGetStringi not available
            const char* ext = nullptr;
#endif
            if (ext) {
                if (strstr(ext, "GL_ARB_buffer_storage")) capabilities_.persistentMapping = true;
                if (strstr(ext, "GL_ARB_draw_indirect")) capabilities_.indirectRendering = true;
                if (strstr(ext, "GL_ARB_compute_shader")) capabilities_.computeShaders = true;
                if (strstr(ext, "GL_ARB_shader_storage_buffer_object")) capabilities_.shaderStorageBuffers = true;
                if (strstr(ext, "GL_ARB_multi_draw_indirect")) capabilities_.multiDrawIndirect = true;
            }
        }
    } else {
        // Legacy extension string (deprecated but fallback)
        const char* extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        if (extensions) {
            if (strstr(extensions, "GL_ARB_buffer_storage")) capabilities_.persistentMapping = true;
            if (strstr(extensions, "GL_ARB_draw_indirect")) capabilities_.indirectRendering = true;
            if (strstr(extensions, "GL_ARB_compute_shader")) capabilities_.computeShaders = true;
            if (strstr(extensions, "GL_ARB_shader_storage_buffer_object")) capabilities_.shaderStorageBuffers = true;
            if (strstr(extensions, "GL_ARB_multi_draw_indirect")) capabilities_.multiDrawIndirect = true;
        }
    }

    // Also check by version (extensions are core in newer versions)
    if (capabilities_.majorVersion > 4 || 
        (capabilities_.majorVersion == 4 && capabilities_.minorVersion >= 4)) {
        capabilities_.persistentMapping = true;
    }
    if (capabilities_.majorVersion > 4 || 
        (capabilities_.majorVersion == 4 && capabilities_.minorVersion >= 3)) {
        capabilities_.computeShaders = true;
        capabilities_.shaderStorageBuffers = true;
        capabilities_.multiDrawIndirect = true;
    }
    if (capabilities_.majorVersion > 4 || 
        (capabilities_.majorVersion == 4 && capabilities_.minorVersion >= 0)) {
        capabilities_.indirectRendering = true;
    }

    // Print capabilities
    std::cout << "\n=== GPU Capabilities ===" << std::endl;
    std::cout << "OpenGL " << capabilities_.majorVersion << "." << capabilities_.minorVersion << std::endl;
    std::cout << "Persistent Mapping: " << (capabilities_.persistentMapping ? "YES" : "NO") << std::endl;
    std::cout << "Indirect Rendering: " << (capabilities_.indirectRendering ? "YES" : "NO") << std::endl;
    std::cout << "Compute Shaders: " << (capabilities_.computeShaders ? "YES" : "NO") << std::endl;
    std::cout << "Shader Storage Buffers: " << (capabilities_.shaderStorageBuffers ? "YES" : "NO") << std::endl;
    std::cout << "Multi-Draw Indirect: " << (capabilities_.multiDrawIndirect ? "YES" : "NO") << std::endl;
    std::cout << "========================\n" << std::endl;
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

