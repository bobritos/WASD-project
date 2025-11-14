#pragma once
#include <vector>
#include <glm/glm.hpp>

class World {
public:
    World();
    void Draw(unsigned shaderProgram) const;

private:
    struct Tree {
        glm::vec3 basePos;
        float trunkHeight;
        float crownRadius;
        float noise;
    };
    std::vector<Tree> trees;
};
