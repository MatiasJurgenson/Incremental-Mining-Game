#include <iostream>
#include <vector>
#include <map>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "perlin.hpp"
#include "shader_utils.hpp"

#include "geometry.hpp"
#include "character.hpp"
#include "characterRenderer.hpp"
#include "collision.hpp"

const int world_width = 64;
const int world_height = 256;
const float perlin_width = static_cast<float>(world_width) / 5;
const float perlin_height = static_cast<float>(world_height) / 5;
int window_width = 1280;
int window_height = 960;

#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(TASK_ROOT_PATH, B)

std::vector<double> world(world_width * world_height, 0);
shader_prog shader(ADD_ROOT("shaders/block.vert.glsl"), ADD_ROOT("shaders/block.frag.glsl"));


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

void cameraUpdate(Camera* main_camera, Character& character) {
  main_camera->position = glm::vec3(character.position, 5);
  main_camera->view = glm::lookAt(
    main_camera->position,
    glm::vec3(character.position, 0),
    glm::vec3(0, 1, 0)
  );
}

// ---------- camera movement ----------


static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (action == GLFW_PRESS || action == GLFW_REPEAT) {
    if (key == GLFW_KEY_ESCAPE) {
      glfwSetWindowShouldClose(window, GL_TRUE);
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

  init_keyboard(keyboard);

  glfwSetKeyCallback(win, key_callback);

  shader.use();

  generate_world(world, world_width, world_height, perlin_width, perlin_height);
  block_renderer block = block_renderer(shader);

  // Character
  Quad charModel = createQuad();
  Character character = Character(glm::vec2(640.0f, 50.0f));
  CharacterRenderer renderChar = CharacterRenderer(shader, charModel);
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

  glClearColor(0.0f, 1.0f, 0.0f, 1.0f); // background color
  double previous_time = glfwGetTime();
  // main game loop
  while (!glfwWindowShouldClose(win)) {
    glClear(GL_COLOR_BUFFER_BIT);
    double current_time = glfwGetTime();
    double delta_time = current_time - previous_time;

    input(delta_time, 300.f, main_camera, character);
    cameraUpdate(main_camera, character);

    shader.uniformMatrix4fv("projection", main_camera->projection);
    shader.uniformMatrix4fv("view", main_camera->view);

    draw_world(world, world_width, world_height, block, 20.f, .5f);

    // Character
    character.update(delta_time);
    
    // Collision: x-axis
    character.position.x += character.velocity.x * delta_time;
    resolveCollision(character, playerCollision, world, 20.0f, world_width, world_height, Axis::X);

    // Collision: y-axis
    character.position.y += character.velocity.y * delta_time;
    character.onGround = false;
    resolveCollision(character, playerCollision, world, 20.0f, world_width, world_height, Axis::Y);

    renderChar.draw(character);

    glfwSwapBuffers(win);
    glfwPollEvents();
    previous_time = current_time;
  }

  destroyQuad(charModel);
  glfwTerminate();
  exit(EXIT_SUCCESS);
}
