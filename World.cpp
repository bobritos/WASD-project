#include "World.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace glm;

static void drawCube(GLuint prog, const mat4& m, const vec3& col, const vec3& e = vec3(0)) {
    GLint modelLoc = glGetUniformLocation(prog, "model");
    GLint colorLoc = glGetUniformLocation(prog, "color");
    GLint emisLoc = glGetUniformLocation(prog, "emissive");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, value_ptr(m));
    glUniform3fv(colorLoc, 1, &col[0]);
    glUniform3fv(emisLoc, 1, &e[0]);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

static float hash2i(int x, int z) {
    return fract(sin(dot(vec2(x, z), vec2(12.9898f, 78.233f))) * 43758.5453f);
}

World::World() {
    for (int gx = -15; gx <= 15; ++gx) {
        for (int gz = -15; gz <= 15; ++gz) {
            if (abs(gx) < 2 && abs(gz) < 2) continue;
            float n = hash2i(gx, gz);
            if (n < 0.55f) continue;

            Tree t;
            t.basePos = vec3(gx * 5.0f, 0.0f, gz * 5.0f);
            t.trunkHeight = 3.0f + n * 5.0f;
            t.crownRadius = 1.8f + n * 0.8f;
            t.noise = n;
            trees.push_back(t);
        }
    }
}

void World::Draw(unsigned shaderProgram) const {
    // ground
    drawCube(shaderProgram,
        scale(mat4(1), vec3(120.0f, 0.1f, 120.0f)),
        vec3(0.19f, 0.32f, 0.18f));

    // trees
    for (const Tree& t : trees) {
        mat4 trunk = translate(mat4(1), t.basePos + vec3(0, t.trunkHeight * 0.5f, 0));
        trunk = scale(trunk, vec3(0.6f, t.trunkHeight, 0.6f));
        drawCube(shaderProgram, trunk, vec3(0.38f, 0.23f, 0.12f));

        mat4 crown = translate(mat4(1), t.basePos + vec3(0, t.trunkHeight + 0.8f, 0));
        crown = scale(crown, vec3(t.crownRadius, 2.0f, t.crownRadius));
        drawCube(shaderProgram, crown, vec3(0.10f, 0.55f, 0.20f));
    }
}
