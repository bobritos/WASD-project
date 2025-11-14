#pragma once
struct GLFWwindow;

struct Input {
    bool W = false;
    bool A = false;
    bool S = false;
    bool D = false;
    bool Shift = false;
    bool Jump = false;

    void Poll(GLFWwindow* window);
};
