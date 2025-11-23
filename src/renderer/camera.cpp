#include "camera.h"
#include <cmath>
#include <algorithm>

Camera::Camera() 
    : position_(0.0f, 0.0f, 10.0f),
      target_(0.0f, 0.0f, 0.0f),
      up_(0.0f, 1.0f, 0.0f),
      fov_(45.0f),
      nearPlane_(0.1f),
      farPlane_(1000.0f),
      yaw_(-90.0f),
      pitch_(0.0f),
      distance_(10.0f),
      followMode_(false),
      followOffset_(0.0f, 5.0f, 10.0f) {
}

Camera::~Camera() {
}

void Camera::setPosition(const glm::vec3& position) {
    position_ = position;
    updateTargetFromPosition();
}

void Camera::setTarget(const glm::vec3& target) {
    target_ = target;
    updatePositionFromTarget();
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

void Camera::rotate(float yaw, float pitch) {
    yaw_ += yaw;
    pitch_ += pitch;
    
    // Clamp pitch
    pitch_ = std::clamp(pitch_, -89.0f, 89.0f);
    
    updatePositionFromAngles();
}

void Camera::zoom(float delta) {
    distance_ += delta;
    distance_ = std::max(1.0f, distance_);
    updatePositionFromAngles();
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
    
    // Calculate camera position relative to target
    glm::vec3 right = glm::normalize(glm::cross(targetForward, up_));
    glm::vec3 up = glm::normalize(glm::cross(right, targetForward));
    
    position_ = targetPosition + 
                followOffset_.x * right + 
                followOffset_.y * up + 
                followOffset_.z * targetForward;
    
    target_ = targetPosition;
}

void Camera::reset() {
    position_ = glm::vec3(0.0f, 0.0f, 10.0f);
    target_ = glm::vec3(0.0f, 0.0f, 0.0f);
    up_ = glm::vec3(0.0f, 1.0f, 0.0f);
    yaw_ = -90.0f;
    pitch_ = 0.0f;
    distance_ = 10.0f;
    followMode_ = false;
}

void Camera::updatePositionFromAngles() {
    float yawRad = glm::radians(yaw_);
    float pitchRad = glm::radians(pitch_);
    
    position_.x = target_.x + distance_ * cosf(pitchRad) * cosf(yawRad);
    position_.y = target_.y + distance_ * sinf(pitchRad);
    position_.z = target_.z + distance_ * cosf(pitchRad) * sinf(yawRad);
}

void Camera::updateTargetFromPosition() {
    glm::vec3 direction = glm::normalize(target_ - position_);
    distance_ = glm::length(target_ - position_);
    
    yaw_ = glm::degrees(atan2f(direction.z, direction.x));
    pitch_ = glm::degrees(asinf(direction.y));
}

void Camera::updatePositionFromTarget() {
    updatePositionFromAngles();
}

