#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>

using namespace glm;

Camera::Camera(float fovDeg, float aspect_, float nearPlane, float farPlane)
    : yaw(0.0f),
    pitch(-20.0f),
    dist(7.0f),
    fov(fovDeg),
    aspect(aspect_),
    nearP(nearPlane),
    farP(farPlane),
    target(0.0f, 1.6f, 0.0f)
{
}

void Camera::SetAspect(float a) {
    aspect = a;
}

void Camera::UpdateOrbitTarget(const vec3& t) {
    target = t;
}

void Camera::ProcessMouse(float dx, float dy) {
    yaw -= dx * 0.1f;
    pitch -= dy * 0.1f;
    pitch = clamp(pitch, -60.0f, 15.0f);
}

void Camera::ProcessScroll(float dy) {
    dist -= dy * 0.4f;
    dist = clamp(dist, 3.0f, 12.0f);
}

vec3 Camera::GetPosition() const {
    float yr = radians(yaw);
    float pr = radians(pitch);
    vec3 camDir = normalize(vec3(sin(yr) * cos(pr), sin(-pr), cos(yr) * cos(pr)));
    vec3 camPos = target - camDir * dist;
    return camPos;
}

mat4 Camera::GetViewMatrix() const {
    vec3 camPos = GetPosition();
    return lookAt(camPos, target, vec3(0, 1, 0));
}

mat4 Camera::GetProjMatrix() const {
    return perspective(radians(fov), aspect, nearP, farP);
}
