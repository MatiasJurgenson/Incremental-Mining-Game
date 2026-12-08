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
#include "dots_network.hpp"
#include "upgrades.hpp"

const int world_width = 64;
const int world_height = 256;
const float perlin_width = static_cast<float>(world_width) / 5;
const float perlin_height = static_cast<float>(world_height) / 5;
int window_width = 1280;
int window_height = 960;
const float BLOCK_SIZE = 100.0f;
const float SPEED = 300.0f;

#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(TASK_ROOT_PATH, B)

std::vector<double> world(world_width * world_height, 0);
shader_prog shader_block(ADD_ROOT("shaders/block.vert.glsl"), ADD_ROOT("shaders/block.frag.glsl"));
shader_prog shader_dots(ADD_ROOT("shaders/dots_network.vert.glsl"), ADD_ROOT("shaders/dots_network.frag.glsl"));
shader_prog lightingShader(ADD_ROOT("shaders/block.vert.glsl"), ADD_ROOT("shaders/lighting.frag.glsl"));
shader_prog jfaShader(ADD_ROOT("shaders/fullscreen.vert.glsl"), ADD_ROOT("shaders/jfa.frag.glsl"));
shader_prog seedShader(ADD_ROOT("shaders/fullscreen.vert.glsl"), ADD_ROOT("shaders/seed.frag.glsl"));
shader_prog distanceShader(ADD_ROOT("shaders/fullscreen.vert.glsl"), ADD_ROOT("shaders/distance.frag.glsl"));
shader_prog raymarchShader(ADD_ROOT("shaders/fullscreen.vert.glsl"), ADD_ROOT("shaders/raymarch.frag.glsl"));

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
  if (SCREEN == "upgrade" &&
      button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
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

// base stats for upgrades
int sixth_sense_lvl = 0;
int mining_speed = 1;
int stamina = 100;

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
  block_renderer block = block_renderer(shader_block);
  upgrade_renderer upgrade = upgrade_renderer(shader_block);

  std::cout << "Compiling lighting Shader..." << std::endl;
  lightingShader.use();
  std::cout << "Compiling seed Shader..." << std::endl;
  seedShader.use();
  std::cout << "Compiling JFA Shader..." << std::endl;
  jfaShader.use();
  std::cout << "Compiling distance Shader..." << std::endl;
  distanceShader.use();
  std::cout << "Compiling raymarch Shader..." << std::endl;
  raymarchShader.use();
  std::cout << "Compiling block Shader..." << std::endl;
  shader_block.use();


  // Character
  Quad charModel = createQuad();
  Character character = Character(glm::vec2(640.0f, 50.0f));
  CharacterRenderer renderChar = CharacterRenderer(shader_block, charModel);
  CharacterRenderer lightCharRenderer(lightingShader, charModel);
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
  //Renderer quad
  Quad rendererQuad = createQuad();

  glClearColor(0.0f, 1.0f, 0.0f, 1.0f); // background color
  double previous_time = glfwGetTime();

  //Lighting
  GLuint lightingTexture;
  glGenTextures(1, &lightingTexture);
  glBindTexture(GL_TEXTURE_2D, lightingTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, window_width, window_height, 0, GL_RGBA, GL_FLOAT, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  //Lighting Framebuffer
  GLuint lightingFrameBuffer;
  glGenFramebuffers(1, &lightingFrameBuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, lightingFrameBuffer);

  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,lightingTexture,0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      std::cerr << "Lighting framebuffer is incomplete!" << std::endl;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  //JFA Ping Pong textures: A
  GLuint jfaTextureA;
  glGenTextures(1, &jfaTextureA);
  glBindTexture(GL_TEXTURE_2D, jfaTextureA);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, window_width, window_height, 0, GL_RGBA, GL_FLOAT, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  //Framebuffer
  GLuint jfaFrameBufferA;
  glGenFramebuffers(1, &jfaFrameBufferA);
  glBindFramebuffer(GL_FRAMEBUFFER, jfaFrameBufferA);

  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,jfaTextureA,0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      std::cerr << "Framebuffer A is incomplete!" << std::endl;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  //JFA Ping Pong textures: B
  GLuint jfaTextureB;
  glGenTextures(1, &jfaTextureB);
  glBindTexture(GL_TEXTURE_2D, jfaTextureB);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, window_width, window_height, 0, GL_RGBA, GL_FLOAT, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  GLuint jfaFrameBufferB;
  glGenFramebuffers(1, &jfaFrameBufferB);
  glBindFramebuffer(GL_FRAMEBUFFER, jfaFrameBufferB);

  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,jfaTextureB,0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      std::cerr << "Framebuffer B is incomplete!" << std::endl;
  }

  //Distance texture
  GLuint distanceTexture;
  glGenTextures(1, &distanceTexture);
  glBindTexture(GL_TEXTURE_2D, distanceTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, window_width, window_height, 0, GL_RGBA, GL_FLOAT, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  GLuint distanceFrameBuffer;
  glGenFramebuffers(1, &distanceFrameBuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, distanceFrameBuffer);

  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,distanceTexture,0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      std::cerr << "Distance Framebuffer is incomplete!" << std::endl;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  GLuint jfaTextures[2] = {jfaTextureA, jfaTextureB};
  GLuint jfaFrameBuffers[2] = {jfaFrameBufferA, jfaFrameBufferB};

  glBindFramebuffer(GL_FRAMEBUFFER, 0);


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

      shader_block.uniformMatrix4fv("projection", main_camera->projection);
      shader_block.uniformMatrix4fv("view", main_camera->view);

      draw_world(world, world_width, world_height, block, BLOCK_SIZE, .5f,
                 glm::vec2(main_camera->position.x, main_camera->position.y),
                 glm::vec2(window_width, window_height));

      // Character
      character.update(delta_time);
      
      // Collision: x-axis
      character.position.x += character.velocity.x * delta_time;
      resolveCollision(character, playerCollision, world, BLOCK_SIZE, world_width, world_height, Axis::X);

      // Collision: y-axis
      character.position.y += character.velocity.y * delta_time;
      character.onGround = false;
      resolveCollision(character, playerCollision, world, BLOCK_SIZE, world_width, world_height, Axis::Y);

      // Render lighting
      glBindFramebuffer(GL_FRAMEBUFFER, lightingFrameBuffer);
      glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      glUseProgram(static_cast<GLuint>(lightingShader));

      lightingShader.uniformMatrix4fv("projection", main_camera->projection);
      lightingShader.uniformMatrix4fv("view", main_camera->view);

      //blocks dont emit light
      lightingShader.uniform3f("emission", 0.0f, 0.0f, 0.0f);
      draw_world(world, world_width, world_height, block, 20.f, .5f, lightingShader);

      //character emits light
      lightingShader.uniform3f("emission", 0.7f, 0.5f, 0.1f);
      lightCharRenderer.draw(character);

      if (delta_time > 0.033) {
        std::cout << "Slow frame: " << delta_time << "s\n";
      }

      //Seed shader
      glBindFramebuffer(GL_FRAMEBUFFER, jfaFrameBufferA);
      glUseProgram(static_cast<GLuint>(seedShader));

      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, lightingTexture);

      seedShader.uniform2f("resolution", float(window_width), float(window_height));
      seedShader.uniform1i("sceneTexture", 1);

      glBindVertexArray(rendererQuad.VAO);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, 0);
    
      //JFA
      int passes = ceil(log2(fmax(window_width, window_height)));
      int readIndex = 0;
      int writeIndex = 1;

      glUseProgram(static_cast<GLuint>(jfaShader));

      for (int i = 0; i < passes; i++) {
        int offset = 1 << (passes - i - 1);

        jfaShader.uniform1f("offset", offset);
        jfaShader.uniform1i("inputTexture", 0);
        jfaShader.uniform2f("resolution", float(window_width), float (window_height));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, jfaTextures[readIndex]);

        glBindFramebuffer(GL_FRAMEBUFFER, jfaFrameBuffers[writeIndex]);

        glBindVertexArray(rendererQuad.VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, 0);

        std::swap(readIndex, writeIndex);
      }

      //Write distances based on JFA
      glBindFramebuffer(GL_FRAMEBUFFER, distanceFrameBuffer);

      glUseProgram(static_cast<GLuint>(distanceShader));

      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, jfaTextures[readIndex]);

      distanceShader.uniform1i("jfaTexture", 0);
      distanceShader.uniform2f("resolution", float(window_width), float(window_height));
    
      //draw distance
      glBindVertexArray(rendererQuad.VAO);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, 0);

      //Use raymarch shader
      glBindFramebuffer(GL_FRAMEBUFFER, 0);

      glUseProgram(static_cast<GLuint>(raymarchShader));

      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, distanceTexture);

      raymarchShader.uniform1i("distanceTexture", 0);
      raymarchShader.uniform1i("sceneTexture", 1);
      raymarchShader.uniform2f("resolution", float(window_width), float(window_height));

      glBindVertexArray(rendererQuad.VAO);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, 0);

      // Render normal game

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
