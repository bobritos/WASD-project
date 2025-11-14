#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    Camera(float fovDeg, float aspect, float nearPlane, float farPlane);

    void SetAspect(float aspect);
    void UpdateOrbitTarget(const glm::vec3& target);
    void ProcessMouse(float dx, float dy);
    void ProcessScroll(float dy);

    float       GetYawDeg()   const { return yaw; }
    glm::vec3   GetPosition() const;   // <-- мнбне

    glm::mat4   GetViewMatrix() const;
    glm::mat4   GetProjMatrix() const;

private:
    float yaw;
    float pitch;
    float dist;

    float fov;
    float aspect;
    float nearP;
    float farP;

    glm::vec3 target;
};
