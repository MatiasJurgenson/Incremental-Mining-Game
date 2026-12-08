#include "dots_network.hpp"
#include <vector>
#include <cstdlib>
#include "shader_utils.hpp"


ConnectedDotsNetwork::ConnectedDotsNetwork() {
    std::vector<glm::vec2> dots;

}

void ConnectedDotsNetwork::generateDots(int numDots, float width, float height) {
    dots.clear();
    for (int i = 0; i < numDots; ++i) {
        float x = static_cast<float>(rand()) / RAND_MAX * width;
        float y = static_cast<float>(rand()) / RAND_MAX * height;
        dots.push_back(glm::vec2(x, y));
    }
}

void ConnectedDotsNetwork::moveDots(double delta) {
    for (auto& dot : dots) {
        const float delta_float = static_cast<float>(delta);
        dot.x += static_cast<float>(rand()) / RAND_MAX * delta_float - delta_float / 2.0f;
        dot.y += static_cast<float>(rand()) / RAND_MAX * delta_float - delta_float / 2.0f;
    }
}

void ConnectedDotsNetwork::draw(shader_prog& shader,
                                float pointSize,
                                bool roundPoints,
                                float viewportWidth,
                                float viewportHeight) {
    draw_dots_network(dots, shader, pointSize, roundPoints, viewportWidth, viewportHeight);
}