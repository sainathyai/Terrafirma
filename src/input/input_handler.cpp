#include "input_handler.h"
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

InputHandler* InputHandler::instance_ = nullptr;

InputHandler::InputHandler(GLFWwindow* window, Camera* camera)
    : window_(window), camera_(camera),
      leftMousePressed_(false), rightMousePressed_(false),
      lastMouseX_(0.0), lastMouseY_(0.0),
      lastRightMouseX_(0.0), lastRightMouseY_(0.0),
      firstMouse_(true), firstRightMouse_(true) {
    instance_ = this;
    for (int i = 0; i < 1024; ++i) {
        keys_[i] = false;
    }
}

InputHandler::~InputHandler() {
    if (instance_ == this) {
        instance_ = nullptr;
    }
}

void InputHandler::setupCallbacks() {
    glfwSetMouseButtonCallback(window_, mouseButtonCallback);
    glfwSetCursorPosCallback(window_, cursorPosCallback);
    glfwSetScrollCallback(window_, scrollCallback);
}

void InputHandler::processInput() {
    handleKeyboard();

    // ESC to close
    if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window_, true);
    }
}

void InputHandler::handleKeyboard() {
    float cameraSpeed = 0.1f;
    glm::vec3 moveDelta(0.0f);

    // WASD movement
    if (glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS) {
        moveDelta.z -= cameraSpeed;
    }
    if (glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS) {
        moveDelta.z += cameraSpeed;
    }
    if (glfwGetKey(window_, GLFW_KEY_A) == GLFW_PRESS) {
        moveDelta.x -= cameraSpeed;
    }
    if (glfwGetKey(window_, GLFW_KEY_D) == GLFW_PRESS) {
        moveDelta.x += cameraSpeed;
    }
    if (glfwGetKey(window_, GLFW_KEY_Q) == GLFW_PRESS) {
        moveDelta.y -= cameraSpeed;
    }
    if (glfwGetKey(window_, GLFW_KEY_E) == GLFW_PRESS) {
        moveDelta.y += cameraSpeed;
    }

    if (glm::length(moveDelta) > 0.0f) {
        camera_->translate(moveDelta);
    }

    // Arrow keys for rotation
    if (glfwGetKey(window_, GLFW_KEY_LEFT) == GLFW_PRESS) {
        camera_->rotate(-1.0f, 0.0f);
    }
    if (glfwGetKey(window_, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        camera_->rotate(1.0f, 0.0f);
    }
    if (glfwGetKey(window_, GLFW_KEY_UP) == GLFW_PRESS) {
        camera_->rotate(0.0f, 1.0f);
    }
    if (glfwGetKey(window_, GLFW_KEY_DOWN) == GLFW_PRESS) {
        camera_->rotate(0.0f, -1.0f);
    }

    // Reset camera
    if (glfwGetKey(window_, GLFW_KEY_R) == GLFW_PRESS) {
        camera_->reset();
    }
}

void InputHandler::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    
    // Check if ImGui wants to capture this mouse event
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }
    
    if (!instance_) return;
    
    // Get current mouse position
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            instance_->leftMousePressed_ = true;
            instance_->lastMouseX_ = xpos;
            instance_->lastMouseY_ = ypos;
        } else {
            instance_->leftMousePressed_ = false;
        }
    }
    
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            instance_->rightMousePressed_ = true;
            instance_->lastRightMouseX_ = xpos;
            instance_->lastRightMouseY_ = ypos;
        } else {
            instance_->rightMousePressed_ = false;
        }
    }
}

void InputHandler::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    (void)window;
    
    // Check if ImGui wants to capture mouse movement
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        if (instance_) {
            instance_->leftMousePressed_ = false;
            instance_->rightMousePressed_ = false;
        }
        return;
    }
    
    if (instance_) {
        instance_->handleMouseMovement(xpos, ypos);
    }
}

void InputHandler::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;
    (void)xoffset;
    
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }
    
    if (instance_) {
        instance_->handleMouseScroll(yoffset);
    }
}

void InputHandler::handleMouseMovement(double xpos, double ypos) {
    // Left mouse: Rotate
    if (leftMousePressed_) {
        double deltaX = xpos - lastMouseX_;
        double deltaY = ypos - lastMouseY_;
        
        // Direct 1:1 mapping - each pixel of mouse movement = rotation
        camera_->rotate(static_cast<float>(deltaX), static_cast<float>(-deltaY));
        
        lastMouseX_ = xpos;
        lastMouseY_ = ypos;
    }
    
    // Right mouse: Pan
    if (rightMousePressed_) {
        double deltaX = xpos - lastRightMouseX_;
        double deltaY = ypos - lastRightMouseY_;
        
        // Get camera vectors for screen-space panning
        glm::mat4 viewMatrix = camera_->getViewMatrix();
        glm::vec3 right(viewMatrix[0][0], viewMatrix[1][0], viewMatrix[2][0]);
        glm::vec3 up(viewMatrix[0][1], viewMatrix[1][1], viewMatrix[2][1]);
        
        // Scale by distance for consistent feel
        float distance = camera_->getDistance();
        float panSpeed = 0.002f * std::max(distance, 1.0f);
        
        // Invert direction so dragging moves the view in the same direction as mouse
        glm::vec3 panDelta = (-right * static_cast<float>(deltaX) + up * static_cast<float>(deltaY)) * panSpeed;
        camera_->translate(panDelta);
        
        lastRightMouseX_ = xpos;
        lastRightMouseY_ = ypos;
    }
}

void InputHandler::handleMouseScroll(double yoffset) {
    float distance = camera_->getDistance();
    float zoomSpeed = std::max(distance * 0.15f, 1.0f);
    camera_->zoom(static_cast<float>(-yoffset) * zoomSpeed);
}
