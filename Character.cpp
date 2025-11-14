#include "Character.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace glm;

// --------- физика ----------
static const float kMaxWalk = 3.0f;
static const float kMaxRun = 6.0f;
static const float kAccel = 22.0f;
static const float kFriction = 10.0f;
static const float kGravity = 20.0f;
static const float kJumpPower = 7.4f;

// локальна€ утилита отрисовки куба
static void drawCube(GLuint prog, const mat4& m, const vec3& col, const vec3& e = vec3(0)) {
    GLint modelLoc = glGetUniformLocation(prog, "model");
    GLint colorLoc = glGetUniformLocation(prog, "color");
    GLint emisLoc = glGetUniformLocation(prog, "emissive");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, value_ptr(m));
    glUniform3fv(colorLoc, 1, &col[0]);
    glUniform3fv(emisLoc, 1, &e[0]);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

Character::Character()
    : pos(0.0f),
    vel(0.0f),
    facing(0.0f),
    walkCycle(0.0f),
    idleTime(0.0f),
    grounded(true),
    jumpHeld(false)
{
    // инициализируем родителей костей
    bones[B_ROOT].parent = -1;
    bones[B_SPINE].parent = B_ROOT;
    bones[B_NECK].parent = B_SPINE;
    bones[B_HEAD].parent = B_NECK;
    bones[B_ARM_L].parent = B_SPINE;
    bones[B_FOREARM_L].parent = B_ARM_L;
    bones[B_ARM_R].parent = B_SPINE;
    bones[B_FOREARM_R].parent = B_ARM_R;
    bones[B_LEG_L].parent = B_ROOT;
    bones[B_CALF_L].parent = B_LEG_L;
    bones[B_LEG_R].parent = B_ROOT;
    bones[B_CALF_R].parent = B_LEG_R;
}

void Character::HandleInput(const Input& in, float dt, float camYawDeg) {
    vec3 dir(0.0f);

    if (in.W) dir.z += 1.0f;
    if (in.S) dir.z -= 1.0f;
    if (in.A) dir.x -= 1.0f;
    if (in.D) dir.x += 1.0f;

    float targetSpeed = in.Shift ? kMaxRun : kMaxWalk;

    if (length(dir) > 0.01f) {
        idleTime = 0.0f;

        float angle = atan2(dir.x, dir.z) * 180.0f / 3.14159f;
        angle += camYawDeg;
        facing = mix(facing, angle, dt * 10.0f);

        vec3 fw = normalize(vec3(sin(radians(camYawDeg)), 0, cos(radians(camYawDeg))));
        vec3 rt = normalize(cross(fw, vec3(0, 1, 0)));

        vec3 move = fw * (dir.z) + rt * (dir.x);

        vel += move * kAccel * dt;

        float hs = length(vec2(vel.x, vel.z));
        if (hs > targetSpeed) {
            vel.x *= targetSpeed / hs;
            vel.z *= targetSpeed / hs;
        }
    }
    else {
        idleTime += dt;
        vel.x = mix(vel.x, 0.0f, kFriction * dt);
        vel.z = mix(vel.z, 0.0f, kFriction * dt);
    }

    if (in.Jump && !jumpHeld) {
        jumpHeld = true;
        if (grounded) {
            vel.y = kJumpPower;
            grounded = false;
        }
    }
    if (!in.Jump) jumpHeld = false;
}

void Character::UpdatePhysics(float dt) {
    if (!grounded)
        vel.y -= kGravity * dt;

    pos += vel * dt;

    if (pos.y <= 0.0f) {
        pos.y = 0.0f;
        vel.y = 0.0f;
        grounded = true;
    }
    else {
        grounded = false;
    }
}

void Character::buildPose(float horizSpeed) {
    // проста€ походка: ноги и руки в противофазе
    float legSwingAmp = (horizSpeed > 0.3f) ? 0.8f : 0.25f;
    float armSwingAmp = (horizSpeed > 0.3f) ? 0.7f : 0.2f;

    float legSwing = sin(walkCycle) * legSwingAmp;
    float armSwing = sin(walkCycle + 3.14159f) * armSwingAmp;
    float breathe = sin(idleTime * 2.0f) * 0.03f;

    // ROOT Ч центр таза, чуть выше земли
    {
        mat4 m(1.0f);
        m = translate(m, pos + vec3(0.0f, 0.9f + breathe, 0.0f));
        m = rotate(m, radians(facing), vec3(0, 1, 0));
        bones[B_ROOT].local = m;
    }

    // SPINE Ч грудна€ клетка
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, 0.9f, 0.0f));
        bones[B_SPINE].local = m;
    }

    // NECK
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, 0.9f, 0.0f));
        bones[B_NECK].local = m;
    }

    // HEAD
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, 0.4f, 0.0f));
        bones[B_HEAD].local = m;
    }

    // LEFT ARM (upper)
    {
        mat4 m(1.0f);
        m = translate(m, vec3(-0.8f, 0.6f, 0.0f));
        m = rotate(m, radians(-armSwing * 60.0f), vec3(1, 0, 0));
        bones[B_ARM_L].local = m;
    }
    // LEFT FOREARM
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, -0.9f, 0.0f));
        m = rotate(m, radians(-armSwing * 20.0f), vec3(1, 0, 0));
        bones[B_FOREARM_L].local = m;
    }

    // RIGHT ARM (upper)
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.8f, 0.6f, 0.0f));
        m = rotate(m, radians(armSwing * 60.0f), vec3(1, 0, 0));
        bones[B_ARM_R].local = m;
    }
    // RIGHT FOREARM
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, -0.9f, 0.0f));
        m = rotate(m, radians(armSwing * 20.0f), vec3(1, 0, 0));
        bones[B_FOREARM_R].local = m;
    }

    // LEGS
    {
        mat4 m(1.0f);
        m = translate(m, vec3(-0.4f, 0.0f, 0.0f));
        m = rotate(m, radians(legSwing * 55.0f), vec3(1, 0, 0));
        bones[B_LEG_L].local = m;
    }
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, -1.0f, 0.0f));
        m = rotate(m, radians(-legSwing * 25.0f), vec3(1, 0, 0));
        bones[B_CALF_L].local = m;
    }
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.4f, 0.0f, 0.0f));
        m = rotate(m, radians(-legSwing * 55.0f), vec3(1, 0, 0));
        bones[B_LEG_R].local = m;
    }
    {
        mat4 m(1.0f);
        m = translate(m, vec3(0.0f, -1.0f, 0.0f));
        m = rotate(m, radians(legSwing * 25.0f), vec3(1, 0, 0));
        bones[B_CALF_R].local = m;
    }

    // финальные модельные матрицы по иерархии
    for (int i = 0; i < B_COUNT; ++i) {
        int parent = bones[i].parent;
        if (parent < 0) bones[i].model = bones[i].local;
        else           bones[i].model = bones[parent].model * bones[i].local;
    }
}

void Character::UpdateAnimation(float dt) {
    float hs = length(vec2(vel.x, vel.z));
    if (hs > 0.2f) {
        walkCycle += dt * hs * 3.0f;
        idleTime = 0.0f;
    }
    else {
        idleTime += dt;
    }

    buildPose(hs);
}

void Character::Draw(unsigned shaderProgram) const {
    float t = (float)glfwGetTime();
    float hs = length(vec2(vel.x, vel.z));

    // --- “ќ–— ---
    {
        mat4 m = bones[B_SPINE].model;
        m = scale(m, vec3(0.9f, 1.6f, 0.7f));
        drawCube(shaderProgram, m, vec3(.75f, .65f, .58f));
    }

    // --- √ќЋќ¬ј ---
    {
        mat4 m = bones[B_HEAD].model;
        m = scale(m, vec3(0.7f));
        drawCube(shaderProgram, m, vec3(.9f, .85f, .78f));

        // глаза (как прикреплЄнные к голове)
        float blink = (fmod(t * 0.8f, 1.0f) > 0.95f) ? 0.2f : 1.0f;

        mat4 eyeL = m;
        eyeL = translate(eyeL, vec3(-0.3f, 0.15f, 0.46f));
        eyeL = scale(eyeL, vec3(0.12f, 0.06f * blink, 0.06f));

        mat4 eyeR = m;
        eyeR = translate(eyeR, vec3(0.3f, 0.15f, 0.46f));
        eyeR = scale(eyeR, vec3(0.12f, 0.06f * blink, 0.06f));

        drawCube(shaderProgram, eyeL, vec3(0));
        drawCube(shaderProgram, eyeR, vec3(0));
    }

    // --- –” » ---
    {
        mat4 mL = bones[B_ARM_L].model;
        mL = scale(mL, vec3(0.35f, 1.1f, 0.35f));
        drawCube(shaderProgram, mL, vec3(.73f, .6f, .5f));

        mat4 mLf = bones[B_FOREARM_L].model;
        mLf = scale(mLf, vec3(0.32f, 1.0f, 0.32f));
        drawCube(shaderProgram, mLf, vec3(.73f, .6f, .5f));

        mat4 mR = bones[B_ARM_R].model;
        mR = scale(mR, vec3(0.35f, 1.1f, 0.35f));
        drawCube(shaderProgram, mR, vec3(.73f, .6f, .5f));

        mat4 mRf = bones[B_FOREARM_R].model;
        mRf = scale(mRf, vec3(0.32f, 1.0f, 0.32f));
        drawCube(shaderProgram, mRf, vec3(.73f, .6f, .5f));
    }

    // --- Ќќ√» ---
    {
        mat4 mL = bones[B_LEG_L].model;
        mL = scale(mL, vec3(0.45f, 1.0f, 0.45f));
        drawCube(shaderProgram, mL, vec3(.33f, .33f, .38f));

        mat4 mLf = bones[B_CALF_L].model;
        mLf = scale(mLf, vec3(0.42f, 1.0f, 0.42f));
        drawCube(shaderProgram, mLf, vec3(.33f, .33f, .38f));

        mat4 mR = bones[B_LEG_R].model;
        mR = scale(mR, vec3(0.45f, 1.0f, 0.45f));
        drawCube(shaderProgram, mR, vec3(.33f, .33f, .38f));

        mat4 mRf = bones[B_CALF_R].model;
        mRf = scale(mRf, vec3(0.42f, 1.0f, 0.42f));
        drawCube(shaderProgram, mRf, vec3(.33f, .33f, .38f));
    }

    // --- “≈Ќ№ ---
    {
        mat4 s = translate(scale(mat4(1), vec3(1.8f, 0.01f, 1.8f)),
            pos + vec3(0, 0.05f, 0));
        drawCube(shaderProgram, s, vec3(0));
    }

    // --- —¬≈“яў≈≈—я  ќѕ№® (прив€зываем к правой руке/предплечью) ---
    {
        float glow = 0.5f + 0.5f * abs(sin(t * 3.0f));
        vec3 gcol = vec3(.1f, .8f, 1.0f) * glow;

        mat4 hand = bones[B_FOREARM_R].model;

        // древко
        mat4 shaft = hand;
        shaft = translate(shaft, vec3(0.0f, -0.6f, 0.0f));
        shaft = rotate(shaft, radians(-10.0f), vec3(1, 0, 0));
        shaft = scale(shaft, vec3(.15f, 2.2f, .15f));
        drawCube(shaderProgram, shaft, vec3(.2f, .2f, .25f), gcol * 0.1f);

        // сердцевина
        mat4 core = hand;
        core = translate(core, vec3(0.0f, 0.4f, 0.0f));
        core = scale(core, vec3(.3f));
        drawCube(shaderProgram, core, vec3(.05f, .1f, .2f), gcol);

        // лезвие
        mat4 blade = hand;
        blade = translate(blade, vec3(0.0f, 1.0f, 0.0f));
        blade = scale(blade, vec3(.2f, .8f, .2f));
        drawCube(shaderProgram, blade, vec3(.25f, .25f, .3f), gcol * 1.3f);
    }
}
