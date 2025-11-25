#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

class Camera {
public:
    Camera();
    ~Camera();

    // Set camera position
    void setPosition(const glm::vec3& position);
    glm::vec3 getPosition() const { return position_; }

    // Set camera target (look at point)
    void setTarget(const glm::vec3& target);
    glm::vec3 getTarget() const { return target_; }

    // Set up vector
    void setUp(const glm::vec3& up);
    glm::vec3 getUp() const { return up_; }

    // Get view matrix
    glm::mat4 getViewMatrix() const;

    // Get projection matrix
    glm::mat4 getProjectionMatrix(float aspectRatio) const;

    // Camera movement
    void translate(const glm::vec3& delta);
    void rotate(float deltaX, float deltaY); // Arcball rotation based on mouse delta
    void zoom(float delta);

    // Set projection parameters
    void setFOV(float fov); // In degrees
    void setNearFar(float nearPlane, float farPlane);
    float getFOV() const { return fov_; }

    // Follow mode
    void setFollowMode(bool enabled) { followMode_ = enabled; }
    bool isFollowMode() const { return followMode_; }
    void followTarget(const glm::vec3& targetPosition, const glm::vec3& targetForward);

    // Reset camera
    void reset();
    
    // Set camera angles directly (for 3D perspective setup)
    void setAngles(float yaw, float pitch);
    
    // Set camera distance from target
    void setDistance(float distance);
    float getDistance() const { return distance_; }

private:
    glm::vec3 position_;
    glm::vec3 target_;
    glm::vec3 up_;
    
    float fov_;         // Field of view in degrees
    float nearPlane_;
    float farPlane_;
    
    float distance_;    // Distance from target
    
    bool followMode_;
    glm::vec3 followOffset_;
    
    // Helper methods
    void updatePositionFromDirection();
};

#endif // CAMERA_H

