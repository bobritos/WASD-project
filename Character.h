#pragma once
#include <glm/glm.hpp>
#include "Input.h"

class Character {
public:
    Character();

    void HandleInput(const Input& input, float dt, float camYawDeg);
    void UpdatePhysics(float dt);
    void UpdateAnimation(float dt);
    void Draw(unsigned shaderProgram) const;

    const glm::vec3& GetPosition() const { return pos; }

private:
    // физика
    glm::vec3 pos;
    glm::vec3 vel;
    float     facing;
    float     walkCycle;
    float     idleTime;
    bool      grounded;
    bool      jumpHeld;

    // простой скелет
    enum BoneId {
        B_ROOT = 0,
        B_SPINE,
        B_NECK,
        B_HEAD,
        B_ARM_L,
        B_FOREARM_L,
        B_ARM_R,
        B_FOREARM_R,
        B_LEG_L,
        B_CALF_L,
        B_LEG_R,
        B_CALF_R,
        B_COUNT
    };

    struct Bone {
        int        parent;
        glm::mat4  local;   // local transform
        glm::mat4  model;   // final model matrix
    };

    Bone bones[B_COUNT];

    void buildPose(float horizSpeed); // собираем позу скелета
};
