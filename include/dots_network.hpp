#pragma once
#include <vector>
#include <glm/glm.hpp>

class shader_prog;

class ConnectedDotsNetwork {
public:
    ConnectedDotsNetwork();

    void generateDots(int numDots, float width, float height);
    void moveDots(double delta);
    void draw(shader_prog& shader,
              float pointSize,
              bool roundPoints,
              float viewportWidth,
              float viewportHeight);
    const std::vector<glm::vec2>& GetDots() const { return dots; }
private:
    std::vector<glm::vec2> dots;
};