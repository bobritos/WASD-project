// ============================================================================
// main.cpp Ч Fantasy Forest Character Demo (modular)
// ============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#include "Camera.h"
#include "Character.h"
#include "World.h"
#include "Input.h"

using namespace glm;

const unsigned WIN_W = 1600;
const unsigned WIN_H = 900;

float gDeltaTime = 0.0f;
float gLastTime = 0.0f;

Camera* gCamera = nullptr;
double  gLastMouseX = 0.0;
double  gLastMouseY = 0.0;
bool    gFirstMouse = true;

// простейший куб
float cubeVerts[] = {
 -0.5,-0.5,-0.5, 0.5,-0.5,-0.5, 0.5,0.5,-0.5,
 0.5,0.5,-0.5,-0.5,0.5,-0.5,-0.5,-0.5,-0.5,

 -0.5,-0.5,0.5, 0.5,-0.5,0.5, 0.5,0.5,0.5,
 0.5,0.5,0.5,-0.5,0.5,0.5,-0.5,-0.5,0.5,

 -0.5,0.5,0.5,-0.5,0.5,-0.5,-0.5,-0.5,-0.5,
 -0.5,-0.5,-0.5,-0.5,-0.5,0.5,-0.5,0.5,0.5,

 0.5,0.5,0.5,0.5,0.5,-0.5,0.5,-0.5,-0.5,
 0.5,-0.5,-0.5,0.5,-0.5,0.5,0.5,0.5,0.5,

 -0.5,-0.5,-0.5,0.5,-0.5,-0.5,0.5,-0.5,0.5,
 0.5,-0.5,0.5,-0.5,-0.5,0.5,-0.5,-0.5,-0.5,

 -0.5,0.5,-0.5,0.5,0.5,-0.5,0.5,0.5,0.5,
 0.5,0.5,0.5,-0.5,0.5,0.5,-0.5,0.5,-0.5
};

const char* VS = R"(
#version 330 core
layout(location=0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

out vec3 vWorldPos;

void main() {
    vec4 world = model * vec4(aPos, 1.0);
    vWorldPos  = world.xyz;
    gl_Position = proj * view * world;
}
)";

const char* FS = R"(
#version 330 core
out vec4 FragColor;

in vec3 vWorldPos;

uniform vec3 color;
uniform vec3 emissive;
uniform vec3 lightDir;
uniform vec3 cameraPos;
uniform vec3 fogColor;
uniform float fogDensity;

void main() {
    // ‘ейкова€ нормаль "вверх" дл€ лоу-поли стил€
    vec3 N = normalize(vec3(0.0, 1.0, 0.0));
    vec3 L = normalize(-lightDir);
    vec3 V = normalize(cameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 32.0);

    vec3 base = color * (0.25 + 0.75 * diff) +
                vec3(1.0) * spec * 0.4 +
                emissive;

    // “уман по рассто€нию до камеры
    float dist = length(cameraPos - vWorldPos);
    float fogFactor = clamp(exp(-fogDensity * dist * dist), 0.0, 1.0);

    vec3 finalColor = mix(fogColor, base, fogFactor);
    FragColor = vec4(finalColor, 1.0);
}
)";


GLuint compileShader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512]; glGetShaderInfoLog(sh, 512, nullptr, log);
        std::cerr << "Shader error:\n" << log << std::endl;
    }
    return sh;
}

GLuint makeProgram(const char* vs, const char* fs) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512]; glGetProgramInfoLog(p, 512, nullptr, log);
        std::cerr << "Program link error:\n" << log << std::endl;
    }
    return p;
}

// ----------------- callbacks -----------------
void framebuffer_size_callback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
    if (gCamera) gCamera->SetAspect((float)w / (float)h);
}

void mouse_callback(GLFWwindow*, double xpos, double ypos) {
    if (gFirstMouse) {
        gLastMouseX = xpos;
        gLastMouseY = ypos;
        gFirstMouse = false;
    }
    float dx = (float)(xpos - gLastMouseX);
    float dy = (float)(ypos - gLastMouseY);
    gLastMouseX = xpos;
    gLastMouseY = ypos;

    if (gCamera) gCamera->ProcessMouse(dx, dy);
}

void scroll_callback(GLFWwindow*, double, double yoff) {
    if (gCamera) gCamera->ProcessScroll((float)yoff);
}

// ----------------- main -----------------
int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIN_W, WIN_H,
        "Fantasy Forest Character (modular)", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwTerminate(); return -1;
    }

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glEnable(GL_DEPTH_TEST);

    GLuint shader = makeProgram(VS, FS);

    GLint uView = glGetUniformLocation(shader, "view");
    GLint uProj = glGetUniformLocation(shader, "proj");
    GLint uLight = glGetUniformLocation(shader, "lightDir");
    GLint uCamPos = glGetUniformLocation(shader, "cameraPos");
    GLint uFogCol = glGetUniformLocation(shader, "fogColor");
    GLint uFogDen = glGetUniformLocation(shader, "fogDensity");

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);


    Camera   camera(55.0f, (float)WIN_W / (float)WIN_H, 0.1f, 200.0f);
    World    world;
    Character hero;
    Input    input;

    gCamera = &camera;

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        gDeltaTime = now - gLastTime;
        gLastTime = now;

        input.Poll(window);
        hero.HandleInput(input, gDeltaTime, camera.GetYawDeg());
        hero.UpdatePhysics(gDeltaTime);
        hero.UpdateAnimation(gDeltaTime);

        camera.UpdateOrbitTarget(hero.GetPosition() + glm::vec3(0.0f, 1.6f, 0.0f));

        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 proj = camera.GetProjMatrix();
        glm::vec3 camPos = camera.GetPosition();

        glClearColor(0.35f, 0.55f, 0.85f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader);
        glBindVertexArray(VAO);

        glUniformMatrix4fv(uView, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(uProj, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3f(uLight, -0.4f, -1.0f, -0.2f);
        glUniform3fv(uCamPos, 1, &camPos[0]);
        glUniform3f(uFogCol, 0.35f, 0.55f, 0.85f);
        glUniform1f(uFogDen, 0.008f);



        
        
        world.Draw(shader);
        hero.Draw(shader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
