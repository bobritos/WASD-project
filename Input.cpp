#include "Input.h"
#include <GLFW/glfw3.h>

void Input::Poll(GLFWwindow* window) {
    W = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    A = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    S = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    D = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    Shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    Jump = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
}
