#ifndef UTILS_HPP
#define UTILS_HPP

#include <cmath>
#include <vector>
#include <random>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "character.hpp"
#include "block.hpp"

double uniform_random_nr(double, double);
glm::vec2 create_random_vector_vec2(bool);
void generate_gradient_vectors(std::vector<glm::vec2>&, int, int);
void generate_perlin_noise(std::vector<double>&, int, int, int, int);
void generate_world(std::vector<double>& world_vector, int world_width, int world_height, int perlin_width, int perlin_height, 
  std::vector<Block>& world_blocks_states);

// camera

struct Camera {
  glm::vec3 position;
  glm::mat4 projection;
  glm::mat4 view; 
  float view_w;
  float view_h;
  float aspect_ratio;
  float zoom;
  Camera(glm::vec3 subject, int window_w, int window_h, float zoom) {
    position = subject + glm::vec3(0, 0, 5);
    view = glm::lookAt(
      position,
      subject,
      glm::vec3(0,1,0)
    );
    aspect_ratio = static_cast<float>(window_w) / window_h;
    this->zoom = zoom;
    view_h = window_h * (1 / zoom);
    view_w = aspect_ratio * view_h;
    projection = glm::ortho(-0.5f * view_w, 0.5f * view_w,
      0.5f * view_h, -0.5f * view_h,
      -10.f, 10.f
    );
  }
};

void camera_update(Camera* main_camera, Character& character, float wbl, float wbr, float wbt, float wbb);

#endif
