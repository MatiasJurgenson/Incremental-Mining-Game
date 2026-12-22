#include <iostream>
#include <vector>
#include <map>
#include <cmath>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "perlin.hpp"
#include "shader_utils.hpp"

#include "geometry.hpp"
#include "character.hpp"
#include "characterRenderer.hpp"
#include "collision.hpp"
#include "dots_network.hpp"
#include "upgrades.hpp"
#include "inventory.hpp"
#include "block.hpp"

const int world_width = 64;
const int world_height = 256;
const float perlin_width = static_cast<float>(world_width) / 5;
const float perlin_height = static_cast<float>(world_height) / 5;
int window_width = 1280;
int window_height = 960;
const float BLOCK_SIZE = 100.0f;
const float SPEED = 300.0f;

// base stats for upgrades
int sixth_sense_lvl = 0;
int mining_speed = 1;
int stamina = 100;
int damage = 20;

Inventory inventory;

#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(TASK_ROOT_PATH, B)

std::vector<double> world(world_width * world_height, 0);
shader_prog shader_block(ADD_ROOT("shaders/block.vert.glsl"), ADD_ROOT("shaders/block.frag.glsl"));
shader_prog shader_dots(ADD_ROOT("shaders/dots_network.vert.glsl"), ADD_ROOT("shaders/dots_network.frag.glsl"));
std::string SCREEN = "game";

// ---------- camera movement ----------

struct Camera {
  glm::vec3 position;
  glm::mat4 projection;
  glm::mat4 view; 
  Camera(glm::mat4 in_projection, glm::vec3 subject) {
    position = subject + glm::vec3(0, 0, 5);
    projection = in_projection;
    view = glm::lookAt(
      position,
      subject,
      glm::vec3(0,1,0)
    );
  }
};

std::map<int, bool> keyboard = std::map<int, bool>();
double mouse_x = 0.0;
double mouse_y = 0.0;
bool left_mouse_clicked = false;

void init_keyboard(std::map<int, bool>& keyboard) {
  keyboard.insert(std::make_pair(GLFW_KEY_UP, false));
  keyboard.insert(std::make_pair(GLFW_KEY_DOWN, false));
  keyboard.insert(std::make_pair(GLFW_KEY_LEFT, false));
  keyboard.insert(std::make_pair(GLFW_KEY_RIGHT, false));
  keyboard.insert(std::make_pair(GLFW_KEY_W, false));
  keyboard.insert(std::make_pair(GLFW_KEY_A, false));
  keyboard.insert(std::make_pair(GLFW_KEY_S, false));
  keyboard.insert(std::make_pair(GLFW_KEY_D, false));
}

static void input(float delta_time, float speed, Camera* camera, Character& character) {
  // Camera
  /*
  if (keyboard.at(GLFW_KEY_UP)) {
    camera->position.y -= speed * delta_time;
  }
  if (keyboard.at(GLFW_KEY_DOWN)) {
    camera->position.y += speed * delta_time;
  }
  if (keyboard.at(GLFW_KEY_LEFT)) {
    camera->position.x -= speed * delta_time;
  }
  if (keyboard.at(GLFW_KEY_RIGHT)) {
    camera->position.x += speed * delta_time;
  }
  */

  // Character
  glm::vec2 direction(0.0f);
  if (keyboard.at(GLFW_KEY_W)) {
    character.jump();
  }
  if (keyboard.at(GLFW_KEY_A)) {
    direction.x -= 1.0f;
  }
  //if (keyboard.at(GLFW_KEY_S)) {
    //direction.y +=1.0f;
  //}
  if (keyboard.at(GLFW_KEY_D)) {
    direction.x += 1.0f;
  }
  character.move(direction);

}

void camera_update(Camera* main_camera, Character& character) {
  main_camera->position = glm::vec3(character.position, 5);
  main_camera->view = glm::lookAt(
    main_camera->position,
    glm::vec3(character.position, 0),
    glm::vec3(0, 1, 0)
  );
}

// ---------- mouse input ----------
static void mouse_callback(GLFWwindow*, double xpos, double ypos) {
  mouse_x = xpos;
  mouse_y = ypos;
}

static void mouse_button_callback(GLFWwindow*, int button, int action, int) {
  if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
    left_mouse_clicked = true;
  }
}

static void upgrade_input(UpgradeMenu& upgrade_menu) {
  if (!left_mouse_clicked) {
    return;
  }

  upgrade_menu.update(static_cast<float>(mouse_x), static_cast<float>(mouse_y), glm::vec2(window_width, window_height), BLOCK_SIZE);
  left_mouse_clicked = false;
  std::cout << "Upgrade-menu click at (" << mouse_x << ", " << mouse_y << ")\n";
}

// ---------- camera movement ----------


static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (action == GLFW_PRESS || action == GLFW_REPEAT) {
    if (key == GLFW_KEY_ESCAPE) {

      glfwSetWindowShouldClose(window, GL_TRUE);
    }
    
    // toggle screen
    if (key == GLFW_KEY_E && action == GLFW_PRESS) {
      if (SCREEN == "game") {
        SCREEN = "upgrade";
      } else if (SCREEN == "upgrade") {
        SCREEN = "game";
      }
      std::cout << "Switched to screen: " << SCREEN << std::endl;
    } else if (keyboard.find(key) != keyboard.end()) {
      keyboard.at(key) = true;
    }
  }
  if (action == GLFW_RELEASE) {
    if (keyboard.find(key) != keyboard.end()) {
      keyboard.at(key) = false;
    }
  }
}

// block update logic
void update_blocks(std::vector<Block>& blocks,
                   glm::vec2 camera_position,
                   glm::vec2 screen_size,
                   glm::vec2 world_view_size,
                   unsigned int block_size) {

  if (!left_mouse_clicked) return;
  left_mouse_clicked = false;
  
  // Convert mouse position to world coordinates
  const glm::vec2 mouse_world(
    camera_position.x - world_view_size.x * 0.5f + static_cast<float>(mouse_x) * world_view_size.x / screen_size.x,
    camera_position.y - world_view_size.y * 0.5f + static_cast<float>(mouse_y) * world_view_size.y / screen_size.y
  );

  // Determine which block the mouse is over
  const int column =
    static_cast<int>(std::floor(mouse_world.x / static_cast<float>(block_size)));
  const int row =
    static_cast<int>(std::floor(mouse_world.y / static_cast<float>(block_size)));

  // Check if the block is within the world bounds
  if (column >= 0 && column < world_width && row >= 0 && row < world_height) {
    Block& block = blocks[row * world_width + column];
    block.take_damage(damage);

    if (block.get_health() <= 0) {
      inventory.update(block.get_type(), 1);
      block.update_type(0); // Change to air
      world[row * world_width + column] = 0.0; // Update world

      std::cout << "Removed block (" << column << ", " << row << ")\n";
      std::cout << "Inventory: ";
      for (int i = 0; i < inventory.get_ore_counts().size(); ++i) {
        std::cout << "Ore type " << i << ": " << inventory.get_ore_counts()[i] << " ";
      }
      std::cout << std::endl;
    }
    
  }
}

void update_upgrade_stats(const UpgradeMenu& upgrade_menu) {
  sixth_sense_lvl = upgrade_menu.get_sixth_sense_lvl();
  mining_speed = upgrade_menu.get_mining_speed();
  stamina = upgrade_menu.get_stamina();
}

int main(int argc, char* argv[]) {
  GLFWwindow* win;

  if (!glfwInit()) {
    exit(EXIT_FAILURE);
  }

  bool isFullscreen = true;
  GLFWmonitor* monitor = NULL;
  const GLFWvidmode* mode = NULL;

  if (isFullscreen) {
    monitor = glfwGetPrimaryMonitor();
    mode = glfwGetVideoMode(monitor);
    window_width = mode->width;
    window_height = mode->height;
  }
  win = glfwCreateWindow(window_width, window_height, "Incremental mining game", monitor, NULL);


  if (!win) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  glfwMakeContextCurrent(win);
  glewExperimental = GL_TRUE;
  GLenum status = glewInit();

  if (status != GLEW_OK) {
    fprintf(stderr, "Error: %s\n", glewGetErrorString(status));
  }

  UpgradeMenu upgradeMenu;

  init_keyboard(keyboard);

  glfwSetKeyCallback(win, key_callback);
  glfwSetCursorPosCallback(win, mouse_callback);
  glfwSetMouseButtonCallback(win, mouse_button_callback);

  generate_world(world, world_width, world_height, perlin_width, perlin_height);

  // Create world blocks based on the generated world data
  // TODO: add ore types
  std::vector<Block> world_blocks_states;
  for (int i = 0; i < world.size(); ++i) {
    if (world[i] > 0.5) { 
      world_blocks_states.emplace_back(1, 100); // Type 1 (stone) block with 100 health
    } else {
      world_blocks_states.emplace_back(0, 0); // Type 0 (air) block with 0 health
    }
  }

  block_renderer block = block_renderer(shader_block);
  upgrade_renderer upgrade = upgrade_renderer(shader_block);
  damage_renderer damage = damage_renderer(shader_block);

  // Character
  Quad charModel = createQuad();
  Character character = Character(glm::vec2(640.0f, 50.0f));
  CharacterRenderer renderChar = CharacterRenderer(shader_block, charModel);
  Collision playerCollision = {
    character.position,
    character.size
  };

  // Camera
  float aspect = static_cast<float>(window_width) / window_height;
  float zoom = 2;
  float viewHeight = window_height * (1 / zoom);
  float viewWidth = aspect * viewHeight;

  Camera* main_camera = new Camera(
    glm::ortho(-0.5f * viewWidth, 0.5f * viewWidth,
               0.5f * viewHeight, -0.5f * viewHeight,
               -10.f, 10.f
    ),
    glm::vec3(character.position, 0)
  );

  // upgrade menu
  ConnectedDotsNetwork dotsNetwork;
  dotsNetwork.generateDots(200, window_width, window_height);

  glClearColor(0.0f, 1.0f, 0.0f, 1.0f); // background color
  double previous_time = glfwGetTime();
  // main game loop
  while (!glfwWindowShouldClose(win)) {
    double current_time = glfwGetTime();
    double delta_time = current_time - previous_time;
    
    // Render upgrade menu
    if (SCREEN == "upgrade") {
      upgrade_input(upgradeMenu);

      glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      dotsNetwork.moveDots(delta_time * 100);
      dotsNetwork.draw(shader_dots, 50.0f, true, window_width, window_height);

      shader_block.use();
      shader_block.uniformMatrix4fv(
        "projection",
        glm::ortho(0.f, static_cast<float>(window_width),
               static_cast<float>(window_height), 0.f,
               -10.f, 10.f));
      shader_block.uniformMatrix4fv("view", glm::mat4(1.0f));

      // blending for upgrade menu
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      draw_upgrade_menu(upgrade, BLOCK_SIZE, glm::vec2(window_width, window_height), upgradeMenu);
      glDisable(GL_BLEND);

      update_upgrade_stats(upgradeMenu);
      

    // Render game
    } else if (SCREEN == "game") {
      shader_block.use();
      glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      
      input(delta_time, 300.0f, main_camera, character);
      camera_update(main_camera, character);

      update_blocks(
        world_blocks_states,
        glm::vec2(main_camera->position.x, main_camera->position.y),
        glm::vec2(window_width, window_height),
        glm::vec2(viewWidth, viewHeight),
        static_cast<unsigned int>(BLOCK_SIZE)
      );

      shader_block.uniformMatrix4fv("projection", main_camera->projection);
      shader_block.uniformMatrix4fv("view", main_camera->view);

      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      draw_world(world, world_blocks_states, world_width, world_height, block, damage, BLOCK_SIZE, .5f,
                 glm::vec2(main_camera->position.x, main_camera->position.y),
                 glm::vec2(window_width, window_height));
      glDisable(GL_BLEND);

      // Character
      character.update(delta_time);
      
      // Collision: x-axis
      character.position.x += character.velocity.x * delta_time;
      resolveCollision(character, playerCollision, world, BLOCK_SIZE, world_width, world_height, Axis::X);

      // Collision: y-axis
      character.position.y += character.velocity.y * delta_time;
      character.onGround = false;
      resolveCollision(character, playerCollision, world, BLOCK_SIZE, world_width, world_height, Axis::Y);

      renderChar.draw(character);

    }

    glfwSwapBuffers(win);
    glfwPollEvents();
    previous_time = current_time;
  }

  destroyQuad(charModel);
  glfwTerminate();
  exit(EXIT_SUCCESS);
}
