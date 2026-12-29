#ifndef SHADER_UTILS_HPP
#define SHADER_UTILS_HPP

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <GL/glew.h>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include <glm/gtc/type_ptr.hpp>

#include "block.hpp"

class UpgradeMenu;
class Inventory;

// ---------- code taken from labs ----------

/**
 * Modified version of code from:
 *  http://stackoverflow.com/questions/2795044/easy-framework-for-opengl-shaders-in-c-c
 */
class shader_prog {
private:
    GLuint vertex_shader = 0, fragment_shader = 0, prog = 0;
    std::string v_source, f_source;
public:
    shader_prog(const char* vertex_shader_filename, const char* fragment_shader_filename);
    void use();
    void free();
    operator GLuint();

    // Shorthands for glUniform specification
    void uniform1i(const char* name, int i);
    void uniform1f(const char* name, float f);
    void uniform2f(const char* name, float x, float y);
    void uniform2i(const char* name, int x, int y);
    void uniform3f(const char* name, float x, float y, float z);
    void uniformMatrix4fv(const char* name, const float* matrix);
    void uniformMatrix4fv(const char* name, glm::mat4 matrix);
    void attribute3fv(const char* name, GLfloat* vecArray, int numberOfVertices);
    GLuint attributeVectorVec3(const char* name, std::vector<glm::vec3> vectorVec3);
};

// ---------- parameters to draw calls ----------

struct Transform {
  glm::vec2 position; // x, y coords
  glm::vec2 scale; // x, y scale
  float rotation; // degrees
};

/*
struct TextParams {
  std::string text;
  glm::vec3 color;
  int viewportWidth, viewportHeight;
};

struct BlockParams {
  int area, oreType;
};

struct UpgradeParams {
  int upgradeId;
  float alpha;
};

struct DamageParams {
  int damageId;
};

struct OreIconParams {
  int oreId;
};

struct UpgradeInfoParams {};

using Parameters = std::variant<
  TextParams,
  BlockParams,
  UpgradeParams,
  DamageParams,
  OreIconParams,
  UpgradeInfoParams
>;

template<class... Ts>
struct overloaded : Ts... {
  using Ts::operator()...;
};

template<class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// ---------- renderers ----------

class Renderer {
  private:
    shader_prog& shader;
    GLuint vao;
    std::vector<GLuint> textures;
    void init();
  public:
    Renderer(shader_prog& in_shader, const std::vector<const char*>& textures);
    ~Renderer();
    void draw(Transform t, const Parameters& params);
};
*/

void transform(shader_prog* shader, Transform transform);

// ---------- rendering one block ----------

class block_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint rocksTexture;
    GLuint oreTexture;
    void init_block();
  public:
    block_renderer(shader_prog&);
    ~block_renderer();
    void draw_block(Transform t, int, int, int);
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
    void draw_upgrade(Transform t, int, float);
};

// ---------- rendering damage ----------

class damage_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint damageTexture;
    void init_damage();
  public:
    damage_renderer(shader_prog&);
    ~damage_renderer();
    void draw_damage(Transform t, int);
};

// ---------- rendering upgrade hover info ----------
class upgrade_info_renderer {
  private:
    shader_prog& shader;
    GLuint upgrade_infoVAO;
    GLuint hoverTexture;
    void init_upgrade_info();
  public:
    upgrade_info_renderer(shader_prog&);
    ~upgrade_info_renderer();
    void draw_upgrade_hover_info();
    void draw_upgrade_info(Transform t);
};

// ---------- rendering ore icons ----------
class ore_icon_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint oreIconsTexture;
    void init_ore_icons();
  public:
    ore_icon_renderer(shader_prog&);
    ~ore_icon_renderer();
    void draw_ore_icon(Transform t, int);
};

// ---------- rendering pickaxe ----------
class pickaxe_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint pickaxeTexture;
    void init_pickaxe();
  public:
    pickaxe_renderer(shader_prog&);
    ~pickaxe_renderer();
    void draw_pickaxe(glm::vec2, glm::vec2, float, int);
};


// ---------- rendering highlight ----------
class highlight_renderer {
  private:
    shader_prog& shader;
    GLuint blockVAO;
    GLuint highlightTexture;
    void init_highlight();
  public:
    highlight_renderer(shader_prog&);
    ~highlight_renderer();
    void draw_highlight(glm::vec2, glm::vec2, float);
};
// ---------- rendering text ----------

struct text_glyph {
    GLuint textureID;
    glm::ivec2 size;
    glm::ivec2 bearing;
    unsigned int advance;
};

class text_renderer {
  private:
    shader_prog& shader;
    GLuint textVAO;
    GLuint textVBO;
    std::map<unsigned char, text_glyph> characters;
    unsigned int fontSize;
    void init_text(const char* fontPath);
  public:
    text_renderer(shader_prog&, const char* fontPath, unsigned int fontSize = 48);
    ~text_renderer();
    void draw_text(const std::string& text, float x, float y, float scale,
                   glm::vec3 color, int viewportWidth, int viewportHeight);
};

// ---------- rendering the world ----------

void draw_world(
  UpgradeMenu&,
  std::vector<double>&,
  std::vector<Block>& world_blocks_states,
  unsigned int,
  unsigned int,
  block_renderer&,
  damage_renderer&,
  unsigned int,
  float,
  glm::vec2,
  glm::vec2);

// ---------- rendering Dots Network ----------

void draw_dots_network(
  const std::vector<glm::vec2>&,
  shader_prog&,
  float,
  bool,
  float,
  float
);

// ---------- rendering Upgrade menu ----------

void draw_upgrade_menu(upgrade_renderer&, unsigned int, glm::vec2, const UpgradeMenu&);

// ---------- rendering upgrade hover info ----------

void draw_upgrade_hover_info(
  upgrade_info_renderer&, 
  ore_icon_renderer&,
  int,
  int,
  text_renderer&, 
  glm::vec2, 
  unsigned int, 
  glm::vec2, 
  const UpgradeMenu&,
  Inventory&
);

// ---------- rendering ore icons ----------

void draw_ore_icons(ore_icon_renderer&);

void draw_ore_amounts(text_renderer&, ore_icon_renderer&, glm::vec2, unsigned int, glm::vec2, Inventory&);

void draw_pickaxe(pickaxe_renderer&, int, int, unsigned int, int, float);

void draw_highlight(highlight_renderer&, int, int, unsigned int);

#endif
