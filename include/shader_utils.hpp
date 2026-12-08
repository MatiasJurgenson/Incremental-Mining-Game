#ifndef SHADER_UTILS_HPP
#define SHADER_UTILS_HPP

#include <string>
#include <vector>
#include <GL/glew.h>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include <glm/gtc/type_ptr.hpp>

class UpgradeMenu;

// ---------- code taken from labs ----------

/**
 * Modified version of code from:
 *  http://stackoverflow.com/questions/2795044/easy-framework-for-opengl-shaders-in-c-c
 */
class shader_prog {
private:
    GLuint vertex_shader, fragment_shader, prog;
    std::string v_source, f_source;
public:
    shader_prog(const char* vertex_shader_filename, const char* fragment_shader_filename);
    void use();
    void free();
    operator GLuint();

    // Shorthands for glUniform specification
    void uniform1i(const char* name, int i);
    void uniform1f(const char* name, float f);
    void uniform3f(const char* name, float x, float y, float z);
    void uniformMatrix4fv(const char* name, const float* matrix);
    void uniformMatrix4fv(const char* name, glm::mat4 matrix);
    void attribute3fv(const char* name, GLfloat* vecArray, int numberOfVertices);
    GLuint attributeVectorVec3(const char* name, std::vector<glm::vec3> vectorVec3);
};

// ---------- code taken from labs ----------


// ---------- rendering one block ----------

class block_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint rocksTexture;
    void init_block();
  public:
    block_renderer(shader_prog&);
    ~block_renderer();
    void draw_block(glm::vec2, glm::vec2, float, int);
};

// ---------- rendering one block ----------

// ---------- rendering upgrade ----------
class upgrade_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint iconsTexture;
    void init_upgrade();
  public:
    upgrade_renderer(shader_prog&);
    ~upgrade_renderer();
    void draw_upgrade(glm::vec2, glm::vec2, float, int, float);
};


// ---------- rendering the world ----------

void draw_world(std::vector<double>&,
                unsigned int,
                unsigned int,
                block_renderer&,
                unsigned int,
                float,
                glm::vec2,
                glm::vec2);

// ---------- rendering the world ----------

// ---------- rendering Dots Network ----------

void draw_dots_network(const std::vector<glm::vec2>&,
                       shader_prog&,
                       float,
                       bool,
                       float,
                       float);

// ---------- rendering Upgrade menu ----------

void draw_upgrade_menu(upgrade_renderer&, unsigned int, glm::vec2, const UpgradeMenu&);

#endif
