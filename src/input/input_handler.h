#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "../renderer/camera.h"
#include <imgui.h>
#include <memory>

class InputHandler {
public:
    InputHandler(GLFWwindow* window, Camera* camera);
    ~InputHandler();

    // Process input (call each frame)
    void processInput();

    // Mouse callbacks
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

    // Set callbacks
    void setupCallbacks();

private:
    GLFWwindow* window_;
    Camera* camera_;

    // Mouse state
    bool leftMousePressed_;
    bool rightMousePressed_;
    double lastMouseX_;
    double lastMouseY_;
    double lastRightMouseX_;  // Separate tracking for right mouse (panning)
    double lastRightMouseY_;
    bool firstMouse_;
    bool firstRightMouse_;

    // Keyboard state
    bool keys_[1024];

    // Static instance for callbacks
    static InputHandler* instance_;

    void handleMouseMovement(double xpos, double ypos);
    void handleMouseScroll(double yoffset);
    void handleKeyboard();
};

#endif // INPUT_HANDLER_H

