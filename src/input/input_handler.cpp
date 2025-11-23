#include "input_handler.h"
#include <iostream>

InputHandler* InputHandler::instance_ = nullptr;

InputHandler::InputHandler(GLFWwindow* window, Camera* camera)
    : window_(window), camera_(camera),
      leftMousePressed_(false), rightMousePressed_(false),
      lastMouseX_(0.0), lastMouseY_(0.0), firstMouse_(true) {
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
    if (instance_) {
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            instance_->leftMousePressed_ = (action == GLFW_PRESS);
        }
        if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            instance_->rightMousePressed_ = (action == GLFW_PRESS);
        }
    }
}

void InputHandler::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (instance_) {
        instance_->handleMouseMovement(xpos, ypos);
    }
}

void InputHandler::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    if (instance_) {
        instance_->handleMouseScroll(yoffset);
    }
}

void InputHandler::handleMouseMovement(double xpos, double ypos) {
    if (firstMouse_) {
        lastMouseX_ = xpos;
        lastMouseY_ = ypos;
        firstMouse_ = false;
    }

    if (leftMousePressed_) {
        float xoffset = static_cast<float>(xpos - lastMouseX_);
        float yoffset = static_cast<float>(lastMouseY_ - ypos); // Reversed

        camera_->rotate(xoffset * 0.1f, yoffset * 0.1f);
    }

    lastMouseX_ = xpos;
    lastMouseY_ = ypos;
}

void InputHandler::handleMouseScroll(double yoffset) {
    camera_->zoom(static_cast<float>(-yoffset));
}

