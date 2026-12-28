#include "utils.hpp"

double uniform_random_nr(double low, double hi) {
  std::random_device dev;
  std::mt19937 rng(dev());
  std::uniform_real_distribution<double> dist(low, hi);
  return dist(rng);
}

glm::vec2 create_random_vector_vec2(bool normalize) {
  double low{-1.0}, high{1.0};
  double x{uniform_random_nr(low, high)}, y{uniform_random_nr(low, high)};

  glm::vec2 res = glm::vec2(x, y);

  if (normalize) return res / glm::length(res);
  else return res;
}

double interpolate_linear(double t, double begin, double end) {
  return begin + t * (end - begin);
}

double interpolate_fifth_order_polynomial(double t) {
  return 6 * pow(t, 5) - 15 * pow(t, 4) + 10 * pow(t, 3);
}

// ---------- gradient vectors ----------

void generate_gradient_vectors(std::vector<glm::vec2>& noise_map, int width, int height) {
  for (int i{}; i < height; ++i) {
    for (int j{}; j < width; ++j) {
      noise_map[i * width + j] = create_random_vector_vec2(true);
    }
  }
}

void generate_perlin_noise(
  std::vector<double>& target,
  int target_width,
  int target_height,
  int perlin_width,
  int perlin_height
) {
  std::vector<glm::vec2> perlin_map(target_width * target_height, glm::vec2(0));
  generate_gradient_vectors(perlin_map, perlin_width, perlin_height);
  double width_scale = static_cast<double>(perlin_width) / target_width;
  double height_scale = static_cast<double>(perlin_height) / target_height;

  for (int i{}; i < target_height; ++i) {
    for (int j{}; j < target_width; ++j) {
      double scaledX = width_scale * j;
      double scaledY = height_scale * i;

      glm::vec2 top_right(floor(scaledX + 1), floor(scaledY + 1)),
        bot_right(floor(scaledX + 1), floor(scaledY)),
        top_left(floor(scaledX), floor(scaledY + 1)),
        bot_left(floor(scaledX), floor(scaledY));

      glm::vec2 distance_vec_top_right(scaledX - top_right.x, scaledY - top_right.y),
        distance_vec_bot_right(scaledX - bot_right.x, scaledY - bot_right.y),
        distance_vec_top_left(scaledX - top_left.x, scaledY - top_left.y),
        distance_vec_bot_left(scaledX - bot_left.x, scaledY - bot_left.y);

      double value_top_right{glm::dot(distance_vec_top_right, perlin_map[top_right.y * perlin_width + top_right.x])},
        value_bot_right{glm::dot(distance_vec_bot_right, perlin_map[bot_right.y * perlin_width + bot_right.x])},
        value_top_left{glm::dot(distance_vec_top_left, perlin_map[top_left.y * perlin_width + top_left.x])},
        value_bot_left{glm::dot(distance_vec_bot_left, perlin_map[bot_left.y * perlin_width + bot_left.x])};

      double tx{scaledX - floor(scaledX)}, ty{scaledY - floor(scaledY)};

      double interp_x = interpolate_fifth_order_polynomial(tx);
      double interp_y = interpolate_fifth_order_polynomial(ty);

      double result_perlin =
        interpolate_linear(interp_x,
          interpolate_linear(interp_y, value_bot_left, value_top_left),
          interpolate_linear(interp_y, value_bot_right, value_top_right)
        ) + 0.5;
      target[i * target_width + j] = result_perlin;
    }
  }
}

void generate_world(
  std::vector<double>& world_vector,
  int world_width,
  int world_height,
  int perlin_width,
  int perlin_height,
  std::vector<Block>& world_blocks_state
) {
  // Create world blocks based on the generated world data
  // 4/5 of world from top to bottom has iron and gold, of that:
  //   top 2/3 generates iron
  //   bottom 2/3 generates gold (there is some overlap)
  // remaining 1/5 has diamond and unobtainium, of which
  //   top 2/3 generates diamond
  //   bottom 1/3 generates unobtainium
  const int begin_iron = 10; // air ends at 10
  const int end_iron = 0.8 * (2. / 3.) * world_height;
  const int begin_gold = end_iron - 0.8 * (1. / 3.) * world_height;
  const int end_gold = 0.8 * world_height;
  const int begin_diamond = end_gold;
  const int end_diamond = begin_diamond + 0.2 * (2. / 3.) * world_height;
  const int begin_unobtainium = end_diamond;
  const int end_unobtainium = world_height;

  std::vector<double> noise_iron(world_width * world_height, 0);
  std::vector<double> noise_gold(world_width * world_height, 0);
  std::vector<double> noise_diamond(world_width * world_height, 0);
  std::vector<double> noise_unobtainium(world_width * world_height, 0);

  generate_perlin_noise(world_vector, world_width, world_height, perlin_width, perlin_height);
  generate_perlin_noise(noise_iron, world_width, world_height, perlin_width * 2, perlin_height * 2);
  generate_perlin_noise(noise_gold, world_width, world_height, perlin_width * 3, perlin_height * 3);
  generate_perlin_noise(noise_diamond, world_width, world_height, perlin_width * 0.5, perlin_height * 0.5);
  generate_perlin_noise(noise_unobtainium, world_width, world_height, perlin_width * 2, perlin_height * 2);

  for (int i = 0; i < world_height; ++i) {
    for (int j = 0; j < world_width; ++j) {
      int block_type = 0; // default Type 0 (air) block with 0 health
      int block_health = 0;
      if (i <= 10) {
        world_vector[i * world_width + j] = 0;
        world_blocks_state.emplace_back(block_type, block_health);
        continue;
      }
      if (world_vector[i * world_width + j] > 0.5) { 
        block_type = 1; // Type 1 (stone) block with 100 health
        block_health = 100;
      } 
      if (begin_iron <= i && i <= end_iron) {
        if (noise_iron[i * world_width + j] > 0.8) { // Type 2 (iron) block with 300 health
          block_type = 2; 
          block_health = 300;
        }
      }
      if (begin_gold <= i && i <= end_gold) {
        if (noise_gold[i * world_width + j] > 0.9) { // Type 3 (gold) block with 400 health
          block_type = 3;
          block_health = 400;
        }
      } else if (begin_diamond <= i && i <= end_diamond) {
        if (noise_diamond[i * world_width + j] > 0.9) { // Type 4 (diamond) block with 1000 health
          block_type = 4;
          block_health = 1000;
        }
      } else if (begin_unobtainium <= i && i <= end_unobtainium) {
        if (noise_unobtainium[i * world_width + j] > 0.9) { // Type 5 (unobtainium) block with 2000 health
          block_type = 5;
          block_health = 2000;
        }
      }
      world_blocks_state.emplace_back(block_type, block_health);
    }
  }
}

// camera

void camera_update(Camera* main_camera, Character& character, float wbl, float wbr, float wbt, float wbb) {
  // don't show world boundaries
  main_camera->position.x = glm::clamp(
    character.position.x,
    float(wbl + 0.5 * main_camera->view_w),
    float(wbr - 0.5 * main_camera->view_w)
  );
  main_camera->position.y = glm::clamp(
    character.position.y,
    float(wbt + 0.5 * main_camera->view_h),
    float(wbb - 0.5 * main_camera->view_h)
  );  
  main_camera->view = glm::lookAt(
    main_camera->position,
    glm::vec3(main_camera->position.x, main_camera->position.y, 0),
    glm::vec3(0, 1, 0)
  ); 
}