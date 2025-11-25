#include "camera.h"
#include <cmath>
#include <algorithm>
#include <glm/gtx/quaternion.hpp>

Camera::Camera() 
    : position_(0.0f, 50.0f, 0.0f),
      target_(0.0f, 0.0f, 0.0f),
      up_(0.0f, 0.0f, -1.0f),
      fov_(45.0f),
      nearPlane_(0.1f),
      farPlane_(1000.0f),
      distance_(50.0f),
      followMode_(false),
      followOffset_(-40.0f, 25.0f, 0.0f) {  // Behind and above the rover (negative X = behind)
}

Camera::~Camera() {
}

void Camera::setPosition(const glm::vec3& position) {
    position_ = position;
    // Update distance based on new position
    distance_ = glm::length(position_ - target_);
}

void Camera::setTarget(const glm::vec3& target) {
    target_ = target;
    distance_ = glm::length(position_ - target_);
}

void Camera::setUp(const glm::vec3& up) {
    up_ = glm::normalize(up);
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position_, target_, up_);
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov_), aspectRatio, nearPlane_, farPlane_);
}

void Camera::translate(const glm::vec3& delta) {
    position_ += delta;
    target_ += delta;
}

void Camera::rotate(float deltaX, float deltaY) {
    // Arcball rotation: rotate camera around target based on mouse movement
    // Full 3D rotation - no angle limits
    
    float sensitivity = 0.002f;  // Radians per pixel (lower = slower rotation)
    
    // Get current camera direction (from target to camera)
    glm::vec3 direction = glm::normalize(position_ - target_);
    
    // Get camera's current right vector from up and direction
    glm::vec3 right = glm::normalize(glm::cross(up_, direction));
    
    // Handle degenerate case
    if (glm::length(right) < 0.001f) {
        // Up and direction are parallel, pick arbitrary right
        right = glm::vec3(1.0f, 0.0f, 0.0f);
        if (std::abs(glm::dot(right, direction)) > 0.9f) {
            right = glm::vec3(0.0f, 0.0f, 1.0f);
        }
        right = glm::normalize(glm::cross(up_, direction));
        if (glm::length(right) < 0.001f) {
            right = glm::vec3(1.0f, 0.0f, 0.0f);
        }
    }
    
    // Recalculate proper up from right and direction
    glm::vec3 localUp = glm::normalize(glm::cross(direction, right));
    
    // Create rotation quaternions
    // Horizontal: rotate around camera's local up axis (screen vertical)
    glm::quat rotH = glm::angleAxis(-deltaX * sensitivity, localUp);
    
    // Vertical: rotate around camera's local right axis (screen horizontal)
    glm::quat rotV = glm::angleAxis(-deltaY * sensitivity, right);
    
    // Combine rotations (apply vertical first, then horizontal)
    glm::quat rotation = rotH * rotV;
    
    // Apply rotation to both direction and up vector
    glm::vec3 newDirection = rotation * direction;
    glm::vec3 newUp = rotation * localUp;
    
    // Normalize
    newDirection = glm::normalize(newDirection);
    newUp = glm::normalize(newUp);
    
    // Update camera position and up
    position_ = target_ + newDirection * distance_;
    up_ = newUp;
}

void Camera::zoom(float delta) {
    distance_ += delta;
    distance_ = std::max(1.0f, distance_);
    updatePositionFromDirection();
}

void Camera::setFOV(float fov) {
    fov_ = std::clamp(fov, 10.0f, 120.0f);
}

void Camera::setNearFar(float nearPlane, float farPlane) {
    nearPlane_ = nearPlane;
    farPlane_ = farPlane;
}

void Camera::followTarget(const glm::vec3& targetPosition, const glm::vec3& targetForward) {
    if (!followMode_) {
        return;
    }
    
    // Use world up for consistent orientation
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    
    // Calculate camera position: behind and above the rover
    // Position camera behind the rover (opposite of forward direction)
    glm::vec3 behind = -glm::normalize(targetForward);
    
    // Offset: behind the rover, then up
    float distanceBehind = 80.0f;
    float heightAbove = 35.0f;
    
    position_ = targetPosition + behind * distanceBehind + worldUp * heightAbove;
    target_ = targetPosition;
    up_ = worldUp;
}

void Camera::reset() {
    target_ = glm::vec3(0.0f, 0.0f, 0.0f);
    distance_ = 80.0f;   // High enough to see all 5 rovers
    
    // Top-down view: camera above, looking down
    position_ = glm::vec3(0.0f, distance_, 0.0f);
    up_ = glm::vec3(0.0f, 0.0f, -1.0f);  // "Forward" on screen is -Z
    
    followMode_ = false;
}

void Camera::setAngles(float yaw, float pitch) {
    // Convert angles to position
    float yawRad = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);
    
    // Spherical to Cartesian
    glm::vec3 direction;
    direction.x = cosf(pitchRad) * cosf(yawRad);
    direction.y = sinf(pitchRad);
    direction.z = cosf(pitchRad) * sinf(yawRad);
    
    position_ = target_ + direction * distance_;
    
    // Update up vector
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    if (std::abs(pitch) > 85.0f) {
        // Near poles, use different up
        up_ = glm::vec3(0.0f, 0.0f, pitch > 0 ? -1.0f : 1.0f);
    } else {
        up_ = glm::normalize(glm::cross(glm::cross(direction, worldUp), direction));
    }
}

void Camera::setDistance(float distance) {
    distance_ = std::max(1.0f, distance);
    updatePositionFromDirection();
}

void Camera::updatePositionFromDirection() {
    glm::vec3 direction = glm::normalize(position_ - target_);
    position_ = target_ + direction * distance_;
}
