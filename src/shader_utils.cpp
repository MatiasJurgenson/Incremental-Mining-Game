#include "shader_utils.hpp"
#include <stdexcept>
#include <cerrno>
#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <cstring>
#include <stdlib.h>
#include <algorithm>
#include <cmath>

#include "texture_util.h"
#include "upgrades.hpp"
#include "block.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
using std::strcpy;

namespace {
    glm::ivec2 block_tile(int areaMask) {
        const bool topleft = (areaMask & (1 << 0)) != 0;
        const bool top = (areaMask & (1 << 1)) != 0;
        const bool topright = (areaMask & (1 << 2)) != 0;
        const bool left = (areaMask & (1 << 3)) != 0;
        const bool right = (areaMask & (1 << 5)) != 0;
        const bool bottomleft = (areaMask & (1 << 6)) != 0;
        const bool bottom = (areaMask & (1 << 7)) != 0;
        const bool bottomright = (areaMask & (1 << 8)) != 0;

        if (areaMask == 511) return {1, 1}; // void
        if (areaMask == 16) return {4, 2}; // solid block
        if (areaMask == 186) return {9, 0}; // x tile

        // corner cases
        if (bottom && right && bottomright && !left && !top) return {0, 0}; // top left corner
        if (top && left && topleft && !right && !bottom) return {2, 2}; // bottom right corner
        if (bottom && left && bottomleft && !right && !top) return {2, 0}; // bottom left corner
        if (top && right && topright && !left && !bottom) return {0, 2}; // top right corner

        // edge cases
        if (!top && bottom && bottomleft && bottomright && left && right) return {1, 0}; // up edge
        if (!left && right && bottomright && topright && top && bottom) return {0, 1}; // left edge
        if (!right && left && bottomleft && topleft && top && bottom) return {2, 1}; // right edge
        if (!bottom && top && topleft && topright && left && right) return {1, 2}; // down edge

        // invertred corner cases
        if (areaMask == 510) return {4, 1}; // empty tile top left
        if (areaMask == 507) return {3, 1}; // empty tile top right
        if (areaMask == 447) return {4, 0}; // empty tile down left
        if (areaMask == 255) return {3, 0}; // empty tile down right

        // pillars
        if (right && left && !bottom && !top) return {7, 0}; // pillar sideways
        if (bottom && top && !right && !left) return {5, 1}; // pillar up

        // pillar edge cases
        if (bottom && !top && !right && !left) return {5, 0}; // pillar up
        if (right && !left && !top && !bottom) return {6, 0}; // pillar left
        if (left && !right && !top && !bottom) return {8, 0}; // pillar right
        if (top && !right && !left && !bottom) return {5, 2}; // pillar down

        //inverted T tiles
        if (areaMask == 506) return {6, 2}; // inverted T up
        if (areaMask == 446) return {7, 2}; // inverted T left
        if (areaMask == 251) return {6, 1}; // inverted T right
        if (areaMask == 191) return {7, 1}; // inverted T down

        // 2 corner tiles
        if (areaMask == 443) return {8, 1}; // 2 corner
        if (areaMask == 254) return {8, 2}; // 2 corner flipped

        // T tiles
        if (left && right && top && !bottom && !topleft && !topright) return {10, 2}; // Top
        if (top && bottom && left && !right && !topleft && !bottomleft) return {11, 2}; // left
        if (top && bottom && right && !left && !topright && !bottomright) return {10, 1}; // right
        if (left && right && bottom && !top && !bottomleft && !bottomright) return {11, 1}; // down

        // T tiles with one void corner
        if (left && right && top && !bottom && !topleft && topright) return {1, 4}; // Top with right void
        if (top && bottom && left && !right && !bottomleft && topleft) return {0, 4}; // left with top void
        if (top && bottom && right && !left && !topright && bottomright) return {1, 5}; // right with down void
        if (left && right && bottom && !top && !bottomright && bottomleft) return {0, 5}; // down with right void
        
        if (left && right && top && !bottom && topleft && !topright) return {4, 4}; // Top with left void
        if (top && bottom && left && !right && bottomleft && !topleft) return {3, 4}; // left with down void
        if (top && bottom && right && !left && topright && !bottomright) return {4, 5}; // right with top void
        if (left && right && bottom && !top && bottomright && !bottomleft) return {3, 5}; // down with left void

        // L tils
        if (bottom && right && !bottomright && !left && !top) return {6, 4}; // top left
        if (top && left && !topleft && !right && !bottom) return {7, 5}; // bottom right   
        if (bottom && left && !bottomleft && !right && !top) return {7, 4}; // top right
        if (top && right && !topright && !left && !bottom) return {6, 5}; // bottom left
        
        // 3 corner tiles
        if (areaMask == 187) return {9, 4}; // void tile top left
        if (areaMask == 190) return {10, 4}; // void tile top right
        if (areaMask == 250) return {9, 5}; // void tile down left
        if (areaMask == 442) return {10, 5}; // void tile down right

        // 
        if (!bottom && !top && !left && !right) return {4, 2}; // solid tile edge case
        
        return {3, 2}; // missing tile
    }
}

namespace {
    glm::ivec2 upgrade_tile(int id) {
        switch (id) {
            case 0: return {0, 0}; // Mining Speed I
            case 1: return {1, 0}; // Mining Speed II
            case 2: return {2, 0}; // Mining Speed III
            case 3: return {0, 1}; // Stamina I
            case 4: return {1, 1}; // Stamina II
            case 5: return {2, 1}; // Stamina III
            case 6: return {0, 2}; // Sixth Sense I
            case 7: return {1, 2}; // Sixth Sense II
            case 8: return {2, 2}; // Sixth Sense III
            case 9: return {0, 3}; // pickaxe up I
            case 10: return {1, 3}; // pickaxe up II
            case 11: return {2, 3}; // pickaxe up III
            default: throw std::out_of_range("Invalid upgrade id");
        }
    }
}
// ---------- code taken from labs ----------

// -------- Utility functions --------------
/**
 * Reads file contents into a string.
 */
std::string get_file_contents(const char *filename) {
    std::ifstream in(filename, std::ios::in | std::ios::binary);
    if (in) return std::string((std::istreambuf_iterator<char>(in)),
                                std::istreambuf_iterator<char>());
    else throw(std::runtime_error(std::string("Failed to read file ") + filename));
}

block_renderer::block_renderer(shader_prog& sp) : shader(sp) {
    this->rocksTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/Rocks.png");
    this->oreTexture   = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/ores.png");

    this->init_block();
}

upgrade_renderer::upgrade_renderer(shader_prog& sp) : shader(sp) {
    this->iconsTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/upgrade_icons.png");

    this->init_upgrade();
}

damage_renderer::damage_renderer(shader_prog& sp) : shader(sp) {
    this->damageTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/break_ani.png");

    this->init_damage();
}

upgrade_info_renderer::upgrade_info_renderer(shader_prog& sp) : shader(sp) {
    this->hoverTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/hover_background.png");

    this->init_upgrade_info();
}

ore_icon_renderer::ore_icon_renderer(shader_prog& sp) : shader(sp) {
    this->oreIconsTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/ore_icons.png");

    this->init_ore_icons();
}

pickaxe_renderer::pickaxe_renderer(shader_prog& sp) : shader(sp) {
    this->pickaxeTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/pickaxe.png");

    this->init_pickaxe();
}

highlight_renderer::highlight_renderer(shader_prog& sp) : shader(sp) {
    this->highlightTexture = load_texture(GL_TEXTURE_2D, GL_RGBA, TASK_ROOT_PATH "/data/highlight.png");

    this->init_highlight();
}

/**
 * Allocates and compiles given shader in OpenGL
 */
GLuint compile(GLuint type, std::string source) {
    GLuint shader = glCreateShader(type);

    // Split the code into separate lines (then the compilation error messages are more informative)
    std::vector<GLchar *> lines;
    std::string line;
    std::istringstream ss(source);
    while(getline(ss, line)) {
        line += '\n';
        GLchar* c_line = (GLchar*)malloc(line.size()+1);
        strcpy(c_line, line.c_str());
        lines.push_back(c_line);
    }

    // Compile the source
    glShaderSource(shader, lines.size(), (const GLchar**)&lines[0], NULL);
    glCompileShader(shader);
    for (unsigned int i = 0; i < lines.size(); i++) free(lines[i]);

    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint length;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, ' ');
        glGetShaderInfoLog(shader, length, &length, &log[0]);
        std::cout << "Shader compilation error: " << log << std::endl;
        throw std::logic_error(log);
        return false;
    }
    return shader;
}

/**
 * Default shaders.
 */
const GLchar *default_vertex_shader =
    "#version 120\n"
    "varying vec4 vertex_color\n;"
    "void main(void) {\n"
    "    gl_Position = ftransform();\n"
    "    vertex_color = gl_Color;\n"
    "}";

const GLchar *default_fragment_shader = // Only supports coloring. Textures require custom stuff.
    "#version 120\n"
    "varying vec4 vertex_color;\n"
    "void main() {\n"
    "    gl_FragColor = vertex_color;\n"
    "}";

shader_prog::shader_prog(const char* vertex_shader_filename, const char* fragment_shader_filename) {
    v_source = vertex_shader_filename == NULL ? std::string((const char*)default_vertex_shader) : get_file_contents(vertex_shader_filename);
    f_source = fragment_shader_filename == NULL ? std::string((const char*)default_fragment_shader) : get_file_contents(fragment_shader_filename);
}

void shader_prog::use() {
    if (prog == 0) {
        vertex_shader = compile(GL_VERTEX_SHADER, v_source);
        fragment_shader = compile(GL_FRAGMENT_SHADER, f_source);
        prog = glCreateProgram();
        glAttachShader(prog, vertex_shader);
        glAttachShader(prog, fragment_shader);
        glLinkProgram(prog);
    }
    glUseProgram(prog);
}

void shader_prog::free() {
    glDeleteProgram(prog);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    prog = 0;
    vertex_shader = 0;
    fragment_shader = 0;
    glUseProgram(0);
}

shader_prog::operator GLuint() {
    return prog;
}

void shader_prog::uniform1i(const char* name, int i) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniform1i(loc, i);
}
void shader_prog::uniform1f(const char* name, float f) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniform1f(loc, f);
}
void shader_prog::uniform2f(const char* name, float x, float y) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniform2f(loc, x, y);
}
void shader_prog::uniform2i(const char* name, int x, int y) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniform2i(loc, x, y);
}
void shader_prog::uniform3f(const char* name, float x, float y, float z) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniform3f(loc, x, y, z);
}
void shader_prog::uniformMatrix4fv(const char* name, const float* matrix) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniformMatrix4fv(loc, 1, GL_FALSE, matrix);
}
void shader_prog::uniformMatrix4fv(const char* name, glm::mat4 matrix) {
    GLint loc = glGetUniformLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(matrix));
}
void shader_prog::attribute3fv(const char* name, GLfloat* vecArray, int numberOfVertices) {
    GLuint vboHandle;
    glGenBuffers(1, &vboHandle);
    glBindBuffer(GL_ARRAY_BUFFER, vboHandle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*numberOfVertices, vecArray, GL_STATIC_DRAW);

    GLuint loc = glGetAttribLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glEnableVertexAttribArray(loc);

    //printf("Enabled location: %d\n", loc);

    glVertexAttribPointer(
        loc, // attribute
        3,                 // number of elements per vertex, here (r,g,b)
        GL_FLOAT,          // the type of each element
        GL_FALSE,          // take our values as-is
        0,                 // no extra data between each position
        0                  // offset of first element
    );
}


GLuint shader_prog::attributeVectorVec3(const char* name, std::vector<glm::vec3> vectorVec3) {
    if (vectorVec3.empty()) {
        return 0;
    }

    GLuint vboHandle;
    glGenBuffers(1, &vboHandle);
    glBindBuffer(GL_ARRAY_BUFFER, vboHandle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*vectorVec3.size()*3, &vectorVec3[0].x, GL_STATIC_DRAW);

    /*float* a = &vectorVec3[0].x;
    for (int i = 0; i < vectorVec3.size(); i++) {
        printf("%f, %f, %f \n", a[i], a[i+1], a[i+2]);
    }*/

    GLuint loc = glGetAttribLocation(prog, name);
    if (loc < 0) printf("WARNING: Location not found in shader program for variable %s.\n", name);
    glEnableVertexAttribArray(loc);

    //printf("Enabled location: %d\n", loc);

    glVertexAttribPointer(
        loc, // attribute
        3,                 // number of elements per vertex, here (r,g,b)
        GL_FLOAT,          // the type of each element
        GL_FALSE,          // take our values as-is
        0,                 // no extra data between each position
        0                  // offset of first element
    );

    return vboHandle;
}

// ---------- Renderer ----------

/*
void Renderer::init() {
  GLuint vbo;
  GLuint ebo;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->vao);
  glGenBuffers(1, &vbo);
  glGenBuffers(1, &ebo);

  glBindVertexArray(this->vao);

  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0); 
}

Renderer::Renderer(shader_prog& sp, const std::vector<const char*>& textures) : shader(sp) {
  std::vector<GLuint> t;
  for (auto* texture : textures) {
    std::string path = std::string(TASK_ROOT_PATH) + "/" + texture;
    t.push_back(load_texture(GL_TEXTURE_2D, GL_RGBA, path.c_str()));  
  }
  this->textures = t;
  this->init();
}

void Renderer::draw(Transform t, const Parameters& p) {
  std::visit(overloaded{
    [&](const TextParams& p) {},
    [&](const BlockParams& p) {},
    [&](const UpgradeParams& p) {},
    [&](const DamageParams& p) {},
    [&](const OreIconParams& p) {},
    [&](const UpgradeInfoParams& p) {}
  }, p);
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &this->vao);
}
*/

// ---------- rendering one block ----------

block_renderer::~block_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

upgrade_renderer::~upgrade_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

damage_renderer::~damage_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

upgrade_info_renderer::~upgrade_info_renderer() {
    glDeleteVertexArrays(1, &this->upgrade_infoVAO);
}

ore_icon_renderer::~ore_icon_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

highlight_renderer::~highlight_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

pickaxe_renderer::~pickaxe_renderer() {
    glDeleteVertexArrays(1, &this->blockVAO);
}

void block_renderer::init_block() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void upgrade_renderer::init_upgrade() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void damage_renderer::init_damage() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void upgrade_info_renderer::init_upgrade_info() {
  GLuint upgrade_infoVBO;
  GLuint upgrade_infoEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->upgrade_infoVAO);
  glGenBuffers(1, &upgrade_infoVBO);
  glGenBuffers(1, &upgrade_infoEBO);

  glBindVertexArray(this->upgrade_infoVAO);

  glBindBuffer(GL_ARRAY_BUFFER, upgrade_infoVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, upgrade_infoEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void ore_icon_renderer::init_ore_icons() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void pickaxe_renderer::init_pickaxe() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

void highlight_renderer::init_highlight() {
  GLuint blockVBO;
  GLuint blockEBO;
  float vertices[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f
  };

  unsigned int indices[] = {
    0, 2, 1,
    2, 3, 1
  };

  glGenVertexArrays(1, &this->blockVAO);
  glGenBuffers(1, &blockVBO);
  glGenBuffers(1, &blockEBO);

  glBindVertexArray(this->blockVAO);

  glBindBuffer(GL_ARRAY_BUFFER, blockVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, blockEBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}

// ---------- rendering text ----------
text_renderer::text_renderer(shader_prog& sp, const char* fontPath, unsigned int fontSize)
    : shader(sp), textVAO(0), textVBO(0), fontSize(fontSize) {
  this->init_text(fontPath);
}

text_renderer::~text_renderer() {
  for (const auto& entry : this->characters) {
    glDeleteTextures(1, &entry.second.textureID);
  }
  glDeleteBuffers(1, &this->textVBO);
  glDeleteVertexArrays(1, &this->textVAO);
}

void text_renderer::init_text(const char* fontPath) {
  FT_Library library = nullptr;
  FT_Face face = nullptr;

  if (FT_Init_FreeType(&library) != 0) {
    throw std::runtime_error("Could not initialize FreeType");
  }
  if (FT_New_Face(library, fontPath, 0, &face) != 0) {
    FT_Done_FreeType(library);
    throw std::runtime_error(std::string("Could not load font: ") + fontPath);
  }

  FT_Set_Pixel_Sizes(face, 0, this->fontSize);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  glGenVertexArrays(1, &this->textVAO);
  glGenBuffers(1, &this->textVBO);
  glBindVertexArray(this->textVAO);
  glBindBuffer(GL_ARRAY_BUFFER, this->textVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  for (unsigned char character = 0; character < 128; ++character) {
    if (FT_Load_Char(face, character, FT_LOAD_RENDER) != 0) {
      continue;
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(
      GL_TEXTURE_2D, 0, GL_RED,
      face->glyph->bitmap.width, face->glyph->bitmap.rows,
      0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    this->characters[character] = text_glyph{
      texture,
      glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
      glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
      static_cast<unsigned int>(face->glyph->advance.x)
    };
  }

  glBindTexture(GL_TEXTURE_2D, 0);
  FT_Done_Face(face);
  FT_Done_FreeType(library);
}

// common transform function

void transform(shader_prog* shader, Transform transform) {
  shader->use();
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::translate(model, glm::vec3(transform.position, 0.0f));

  model = glm::translate(model, glm::vec3(0.5f * transform.scale.x, 0.5f * transform.scale.y, 0.0f));
  model = glm::rotate(model, glm::radians(transform.rotation), glm::vec3(0.0f, 0.0f, 1.0f));
  model = glm::translate(model, glm::vec3(-0.5f * transform.scale.x, -0.5f * transform.scale.y, 0.0f));

  model = glm::scale(model, glm::vec3(transform.scale, 1.0f));

  shader->uniformMatrix4fv("model", model);
}

void text_renderer::draw_text(const std::string& text, float x, float y, float scale,
                              glm::vec3 color, int viewportWidth, int viewportHeight) {
  this->shader.use();
  this->shader.uniformMatrix4fv(
    "projection",
    glm::ortho(0.0f, static_cast<float>(viewportWidth),
               static_cast<float>(viewportHeight), 0.0f)
  );
  this->shader.uniform3f("textColor", color.x, color.y, color.z);
  this->shader.uniform1i("text", 0);

  const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glActiveTexture(GL_TEXTURE0);
  glBindVertexArray(this->textVAO);

  for (unsigned char character : text) {
    const auto glyphIt = this->characters.find(character);
    if (glyphIt == this->characters.end()) {
      continue;
    }

    const text_glyph& glyph = glyphIt->second;
    const float xpos = x + glyph.bearing.x * scale;
    const float ypos = y - glyph.bearing.y * scale;
    const float width = glyph.size.x * scale;
    const float height = glyph.size.y * scale;

    const float vertices[6][4] = {
      { xpos,         ypos + height, 0.0f, 1.0f },
      { xpos,         ypos,          0.0f, 0.0f },
      { xpos + width, ypos,          1.0f, 0.0f },
      { xpos,         ypos + height, 0.0f, 1.0f },
      { xpos + width, ypos,          1.0f, 0.0f },
      { xpos + width, ypos + height, 1.0f, 1.0f }
    };

    glBindTexture(GL_TEXTURE_2D, glyph.textureID);
    glBindBuffer(GL_ARRAY_BUFFER, this->textVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    x += (glyph.advance >> 6) * scale;
  }

  glBindVertexArray(0);
  glBindTexture(GL_TEXTURE_2D, 0);
  if (!blendWasEnabled) {
    glDisable(GL_BLEND);
  }
}

void block_renderer::draw_block(Transform t, int area, int ore_type, int sixth_sense_level) {
  transform(&(this->shader), t);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->rocksTexture);
  this->shader.uniform1i("tileTexture", 0);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, this->oreTexture);

  this->shader.uniform1i("oreTexture", 1);
  this->shader.uniform1i("oreType", ore_type - 2);
  this->shader.uniform2f("oreTextureSize", 128.0f, 32.0f);
  this->shader.uniform1i("sixthSenseLevel", sixth_sense_level);
  const glm::ivec2 tile = block_tile(area);
  this->shader.uniform2f("tileIndex", tile.x, tile.y);
  this->shader.uniform2f("textureSize", 384.0f, 192.0f);
  this->shader.uniform1f("alpha", 1.0f);
  this->shader.uniform2f("tileCount", 12, 6);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void upgrade_renderer::draw_upgrade(Transform t, int upgrade_id, float alpha) {
  transform(&this->shader, t);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->iconsTexture);

  this->shader.uniform1i("tileTexture", 0);
  const glm::ivec2 tile = upgrade_tile(upgrade_id);
  this->shader.uniform2f("tileIndex", tile.x, tile.y);
  this->shader.uniform2f("textureSize", 96.0f, 128.0f);

  this->shader.uniform1f("alpha", alpha);

  this->shader.uniform2f("tileCount", 3.0f, 4.0f);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void damage_renderer::draw_damage(Transform t, int damage_id) {
  transform(&this->shader, t);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->damageTexture);

  this->shader.uniform1i("tileTexture", 0);
  this->shader.uniform2f("tileIndex", damage_id, 0);
  this->shader.uniform2f("textureSize", 160.0f, 32.0f);
  this->shader.uniform1f("alpha", 1.0f);
  this->shader.uniform2f("tileCount", 5, 1);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void ore_icon_renderer::draw_ore_icon(Transform t, int ore_id) {
  transform(&this->shader, t);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->oreIconsTexture);
  this->shader.uniform1i("tileTexture", 0);
  this->shader.uniform2f("tileIndex", ore_id, 0);
  this->shader.uniform2f("textureSize", 160.0f, 32.0f);
  this->shader.uniform1f("alpha", 1.0f);
  this->shader.uniform2f("tileCount", 5, 1);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void upgrade_info_renderer::draw_upgrade_info(Transform t) {
  transform(&this->shader, t); 

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->hoverTexture);
  this->shader.uniform1i("tileTexture", 0);
  this->shader.uniform2f("tileIndex", 0, 0);
  this->shader.uniform2f("textureSize", 96.0f, 64.0f);
  this->shader.uniform1f("alpha", 1.0f);
  this->shader.uniform2f("tileCount", 1, 1);

  glBindVertexArray(this->upgrade_infoVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void pickaxe_renderer::draw_pickaxe(glm::vec2 position, glm::vec2 size, float rotation, int pickaxe_id) {
  this->shader.use();
  glm::mat4 model = glm::mat4(1.0f);

  const glm::vec3 pivot(size.x * 0.85f, size.y * 0.85f, 0.0f); // near handle end

  model = glm::translate(model, glm::vec3(position, 0.0f));
  model = glm::translate(model, pivot);
  model = glm::rotate(model, glm::radians(rotation), glm::vec3(0, 0, 1));
  model = glm::translate(model, -pivot);
  model = glm::scale(model, glm::vec3(size, 1.0f));

  this->shader.uniformMatrix4fv("model", model);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->pickaxeTexture);
  this->shader.uniform1i("tileTexture", 0);
  this->shader.uniform1i("oreType", -1);
  this->shader.uniform2f("tileIndex", static_cast<float>(pickaxe_id), 0.0f);
  this->shader.uniform2f("textureSize", 128.0f, 32.0f);

  this->shader.uniform1f("alpha", 1.0f);

  this->shader.uniform2f("tileCount", 4.0f, 1.0f);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void highlight_renderer::draw_highlight(glm::vec2 position, glm::vec2 size, float rotation) {
  this->shader.use();
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::translate(model, glm::vec3(position, 0.0f));

  model = glm::translate(model, glm::vec3(0.5f * size.x, 0.5f * size.y, 0.0f));
  model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));
  model = glm::translate(model, glm::vec3(-0.5f * size.x, -0.5f * size.y, 0.0f));

  model = glm::scale(model, glm::vec3(size, 1.0f));

  this->shader.uniformMatrix4fv("model", model);

  //bind the texture
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, this->highlightTexture);
  this->shader.uniform1i("tileTexture", 0);
  this->shader.uniform1i("oreType", -1);
  this->shader.uniform2f("tileIndex", 0.0f, 0.0f);
  this->shader.uniform2f("textureSize", 32.0f, 32.0f);

  this->shader.uniform1f("alpha", 1.0f);

  this->shader.uniform2f("tileCount", 1.0f, 1.0f);

  glBindVertexArray(this->blockVAO);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

// ---------- rendering one block ----------


// ---------- rendering the world ----------

void draw_world(
    UpgradeMenu& upgrade_menu,
    std::vector<double>& world,
    std::vector<Block>& world_blocks_states,
    unsigned int world_width,
    unsigned int world_height,
    block_renderer& block,
    damage_renderer& block_damage,
    unsigned int block_size,
    float drawing_threshold,
    glm::vec2 camera_position,
    glm::vec2 viewport_size
) {
  // draw only the blocks that are visible in the viewport                  
  const int first_column = std::max(
      0, static_cast<int>(std::floor((camera_position.x - 0.5 * viewport_size.x) / block_size)));
  const int end_column = std::min(
      static_cast<int>(world_width),
      static_cast<int>(std::ceil((camera_position.x + 0.5 * viewport_size.x) / block_size)));
  const int first_row = std::max(
      0, static_cast<int>(std::floor((camera_position.y - 0.5 * viewport_size.y) / block_size)));
  const int end_row = std::min(
      static_cast<int>(world_height),
      static_cast<int>(std::ceil((camera_position.y + 0.5 * viewport_size.y) / block_size)));
  glm::vec2 size = glm::vec2(block_size);

  for (int i = first_row; i < end_row; ++i) {
    for (int j = first_column; j < end_column; ++j) {
      if (world[i * world_width + j] > drawing_threshold) {
        glm::vec2 position = glm::vec2(j * block_size, i * block_size);

        // This vector will hold the 3x3 area around the current block,
        // where each element is 1 if the corresponding block is solid and 0 if it is empty.
        std::vector<int> area;

        for (int y = -1; y <= 1; ++y) {
          for (int x = -1; x <= 1; ++x) {
            int neighbor_x = j + x;
            int neighbor_y = i + y;

            if (neighbor_x >= 0 && neighbor_x < world_width &&
                neighbor_y >= 0 && neighbor_y < world_height) {
              area.push_back(world[neighbor_y * world_width + neighbor_x] > drawing_threshold ? 1 : 0);
            } else {
              area.push_back(1); // Treat out-of-bounds neighbors as solid blocks
            }
          }
        }

        int areaMask = 0;

        for (int i = 0; i < 9; ++i) {
            if (area[i] != 0) {
                areaMask |= (1 << i);
            }
        }

        int damage_id = world_blocks_states[i * world_width + j].get_damage_level();
        int ore_type = world_blocks_states[i * world_width + j].get_type();

        if (damage_id <= 5) {
            block.draw_block({position, size, 0}, areaMask, ore_type, upgrade_menu.get_sixth_sense_lvl());
            block_damage.draw_damage({position, size, 0}, damage_id);
        }
      }
    }
  }
}

// ---------- rendering the world ----------



// ---------- rendering Dots Network ----------

void draw_dots_network(const std::vector<glm::vec2>& dots,
                       shader_prog& shader,
                       float pointSize,
                       bool roundPoints,
                       float viewportWidth,
                       float viewportHeight) {

    // If there are no dots or the viewport dimensions are invalid, return early
    if (dots.empty() || viewportWidth <= 0.0f || viewportHeight <= 0.0f) {
        return;
    }

    // Function to convert dot coordinates to clip space
    const auto toClipSpace = [viewportWidth, viewportHeight](const glm::vec2& dot) {
        return glm::vec3(
            2.0f * dot.x / viewportWidth - 1.0f,
            1.0f - 2.0f * dot.y / viewportHeight,
            0.0f
        );
    };

    std::vector<glm::vec3> lineVertices;
    std::vector<glm::vec3> pointVertices;
    pointVertices.reserve(dots.size());

    for (const auto& dot : dots) {
        pointVertices.push_back(toClipSpace(dot));
    }

    // Create lines between close dots
    for (size_t i = 0; i < dots.size(); ++i) {
        for (size_t j = i + 1; j < dots.size(); ++j) {
            float distance = glm::distance(dots[i], dots[j]);
            if (distance < 125.0f) { // Connect dots that are close enough
                lineVertices.push_back(toClipSpace(dots[i]));
                lineVertices.push_back(toClipSpace(dots[j]));
            }
        }
    }

    // Draw lines and points
    shader.use();
    if (!lineVertices.empty()) {
        shader.uniform1i("roundPoints", 0);
        GLuint lineVbo = shader.attributeVectorVec3("position", lineVertices);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lineVertices.size()));
        glDeleteBuffers(1, &lineVbo);
    }

    glEnable(GL_PROGRAM_POINT_SIZE);
    shader.uniform1f("pointSize", pointSize);
    shader.uniform1i("roundPoints", roundPoints ? 1 : 0);
    GLuint pointsVbo = shader.attributeVectorVec3("position", pointVertices);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pointVertices.size()));
    glDeleteBuffers(1, &pointsVbo);
}

// ---------- rendering Upgrade menu ----------

void draw_upgrade_menu(upgrade_renderer& upgrade_renderer,
                unsigned int block_size,
                glm::vec2 viewport_size,
                const UpgradeMenu& upgradeMenu) {

    int regular_buffer = 100;

    int buffer_x = (viewport_size.x - 3 * block_size - regular_buffer * 2) / 2;
    int buffer_y = (viewport_size.y - 4 * block_size - regular_buffer * 2) / 2;

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Adjust the position to account for the buffer
            glm::vec2 position = glm::vec2(buffer_x + regular_buffer * j + j * block_size, buffer_y + regular_buffer * i + i * block_size);
            glm::vec2 size = glm::vec2(block_size);
            int upgrade_id = i * 3 + j;
            float alpha = upgradeMenu.get_upgrade_statuses()[upgrade_id];
            upgrade_renderer.draw_upgrade({position, size, 0}, upgrade_id, alpha);
        }
    }
}

// 

//---------- rendering item stats ----------

void draw_ore_icons(ore_icon_renderer& ore_icon_renderer, unsigned int block_size, glm::vec2 offset, int ore_id) {
    int icon_size = block_size / 2; // Size of each ore icon
    glm::vec2 size = glm::vec2(icon_size);
    ore_icon_renderer.draw_ore_icon({offset, size, 0}, ore_id);

}

//---------- rendering upgrade hover info ----------

void draw_upgrade_hover_info(upgrade_info_renderer& upgrade_info_renderer,
                                ore_icon_renderer& ore_icon_renderer,
                                int mouse_x,
                                int mouse_y,
                                text_renderer& text_renderer, 
                                glm::vec2 viewport_size, 
                                unsigned int block_size, 
                                glm::vec2 offset, 
                                const UpgradeMenu& upgradeMenu,
                                Inventory& inventory) {
    // same logic as upgrading
    // get mouse movement all the time
    // if mouse is over an icon
    // draw text
    // show how many ores are needed for the next upgrade
    std::vector<std::string> oreNames = {"Iron", "Gold", "diamond"};

    const std::vector<float> upgradeStatuses = upgradeMenu.get_upgrade_statuses();
    std::vector<glm::vec2> upgradeRequirements = upgradeMenu.get_upgrade_requirements();
    const std::vector<int>& oreAmounts = inventory.get_ore_counts();
    
    int regular_buffer = 100;

    int buffer_x = (viewport_size.x - 3 * block_size - regular_buffer * 2) / 2;
    int buffer_y = (viewport_size.y - 4 * block_size - regular_buffer * 2) / 2;

    glm::vec2 positions[4][3];

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Adjust the position to account for the buffer
            positions[i][j] = glm::vec2(buffer_x + regular_buffer * j + j * block_size, buffer_y + regular_buffer * i + i * block_size);    
        }
    }

    // mining speed upgrades are in the first row (indices 0, 1, 2)
    if (upgradeStatuses[0] == 0.5f || upgradeStatuses[1] == 0.5f || upgradeStatuses[2] == 0.5f) {
        int locked_id = -1;
        for (int i = 0; i < 3; ++i) {
            if (upgradeStatuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the mining speed upgrade
        if (locked_id >= 0 &&
            mouse_x >= positions[0][locked_id].x && mouse_x <= positions[0][locked_id].x + block_size &&
            mouse_y >= positions[0][locked_id].y && mouse_y <= positions[0][locked_id].y + block_size) {

                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Mining Speed Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Increases mining speed";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "by 2x";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 150, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                
                // Draw the required ore icon and amount
                ore_icon_renderer.draw_ore_icon({glm::vec2(mouse_x + 20, mouse_y + 210), glm::vec2(block_size / 2), 0}, upgradeRequirements[locked_id].x);
                std::string oreAmountText = std::to_string(oreAmounts[upgradeRequirements[locked_id].x]) + " / " + std::to_string(static_cast<int>(upgradeRequirements[locked_id].y));
                text_renderer.draw_text(oreAmountText, mouse_x + 70, mouse_y + 250, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }

        int unlocked_id = -1;
        for (int i = 0; i < 3; ++i) {
            if (upgradeStatuses[i] == 1.0f) {
                unlocked_id = i;
                break;
            }
        }

        if (unlocked_id >= 0 &&
            mouse_x >= positions[0][unlocked_id].x && mouse_x <= positions[0][unlocked_id].x + block_size &&
            mouse_y >= positions[0][unlocked_id].y && mouse_y <= positions[0][unlocked_id].y + block_size) {
            
                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Mining Speed Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Increases mining speed";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "by 2x";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 150, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }
    }

    // stamina upgrades are in the second row (indices 3, 4, 5)
    if (upgradeStatuses[3] == 0.5f || upgradeStatuses[4] == 0.5f || upgradeStatuses[5] == 0.5f) {
        int locked_id = -1;
        for (int i = 3; i < 6; ++i) {
            if (upgradeStatuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the stamina upgrade
        if (locked_id >= 3 &&
            mouse_x >= positions[1][locked_id - 3].x && mouse_x <= positions[1][locked_id - 3].x + block_size &&
            mouse_y >= positions[1][locked_id - 3].y && mouse_y <= positions[1][locked_id - 3].y + block_size) {
            
            
                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Stamina Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Increases stamina by 2x";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                
                // Draw the required ore icon and amount
                ore_icon_renderer.draw_ore_icon({glm::vec2(mouse_x + 20, mouse_y + 210), glm::vec2(block_size / 2), 0}, upgradeRequirements[locked_id].x);
                std::string oreAmountText = std::to_string(oreAmounts[upgradeRequirements[locked_id].x]) + " / " + std::to_string(static_cast<int>(upgradeRequirements[locked_id].y));
                text_renderer.draw_text(oreAmountText, mouse_x + 70, mouse_y + 250, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }

        int unlocked_id = -1;
        for (int i = 3; i < 6; ++i) {
            if (upgradeStatuses[i] == 1.0f) {
                unlocked_id = i;
                break;
            }
        }

        if (unlocked_id >= 3 &&
            mouse_x >= positions[1][unlocked_id - 3].x && mouse_x <= positions[1][unlocked_id - 3].x + block_size &&
            mouse_y >= positions[1][unlocked_id - 3].y && mouse_y <= positions[1][unlocked_id - 3].y + block_size) {
            
                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Stamina Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Increases stamina by 2x";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }
    } 

    // sixth sense upgrades are in the last row (indices 6, 7, 8)
    if (upgradeStatuses[6] == 0.5f || upgradeStatuses[7] == 0.5f || upgradeStatuses[8] == 0.5f || upgradeStatuses[6] == 1.0f || upgradeStatuses[7] == 1.0f || upgradeStatuses[8] == 1.0f) {
        int locked_id = -1;
        for (int i = 6; i < 9; ++i) {
            if (upgradeStatuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }

        // Check if the mouse is over the sixth sense upgrade
        if (locked_id >= 6 &&
            mouse_x >= positions[2][locked_id - 6].x && mouse_x <= positions[2][locked_id - 6].x + block_size &&
            mouse_y >= positions[2][locked_id - 6].y && mouse_y <= positions[2][locked_id - 6].y + block_size) {
            
                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Sixth Sense Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Reveals " + oreNames[upgradeRequirements[locked_id].x] + " ores";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                
                // Draw the required ore icon and amount
                ore_icon_renderer.draw_ore_icon({glm::vec2(mouse_x + 20, mouse_y + 210), glm::vec2(block_size / 2), 0}, upgradeRequirements[locked_id].x);
                std::string oreAmountText = std::to_string(oreAmounts[upgradeRequirements[locked_id].x]) + " / " + std::to_string(static_cast<int>(upgradeRequirements[locked_id].y));
                text_renderer.draw_text(oreAmountText, mouse_x + 70, mouse_y + 250, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }

        int unlocked_id = -1;
        for (int i = 6; i < 9; ++i) {
            if (upgradeStatuses[i] == 1.0f) {
                unlocked_id = i;
                break;
            }
        }

        // Check if the mouse is over the sixth sense upgrade
        if (unlocked_id >= 6 &&
            mouse_x >= positions[2][unlocked_id - 6].x && mouse_x <= positions[2][unlocked_id - 6].x + block_size &&
            mouse_y >= positions[2][unlocked_id - 6].y && mouse_y <= positions[2][unlocked_id - 6].y + block_size) {
            
                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Sixth Sense Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Reveals " + oreNames[upgradeRequirements[unlocked_id].x] + " ores";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
            
        }
    }
    
    // pickaxe
    if (upgradeStatuses[9] == 0.5f || upgradeStatuses[10] == 0.5f || upgradeStatuses[11] == 0.5f || upgradeStatuses[9] == 1.0f || upgradeStatuses[10] == 1.0f || upgradeStatuses[11] == 1.0f) {
        int locked_id = -1;
        for (int i = 9; i < 12; ++i) {
            if (upgradeStatuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }

        // Draw the pickaxe upgrade info
        if (locked_id >= 9 &&
            mouse_x >= positions[3][locked_id - 9].x && mouse_x <= positions[3][locked_id - 9].x + block_size &&
            mouse_y >= positions[3][locked_id - 9].y && mouse_y <= positions[3][locked_id - 9].y + block_size) {

                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Pickaxe Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Unlocks " + oreNames[upgradeRequirements[locked_id].x - 1] + " pickaxe";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);

                // Draw the required ore icon and amount
                ore_icon_renderer.draw_ore_icon({glm::vec2(mouse_x + 20, mouse_y + 210), glm::vec2(block_size / 2), 0}, upgradeRequirements[locked_id].x);
                std::string oreAmountText = std::to_string(oreAmounts[upgradeRequirements[locked_id].x]) + " / " + std::to_string(static_cast<int>(upgradeRequirements[locked_id].y));
                text_renderer.draw_text(oreAmountText, mouse_x + 70, mouse_y + 250, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);

        }

        int unlocked_id = -1;
        for (int i = 9; i < 12; ++i) {
            if (upgradeStatuses[i] == 1.0f) {
                unlocked_id = i;
                break;
            }
        }

        // Draw the pickaxe upgrade info
        if (unlocked_id >= 9 &&
            mouse_x >= positions[3][unlocked_id - 9].x && mouse_x <= positions[3][unlocked_id - 9].x + block_size &&
            mouse_y >= positions[3][unlocked_id - 9].y && mouse_y <= positions[3][unlocked_id - 9].y + block_size) {

                // Draw the upgrade info box and text 
                upgrade_info_renderer.draw_upgrade_info({glm::vec2(mouse_x, mouse_y), glm::vec2(block_size * 4.5, block_size * 3), 0});
                std::string upgradeText = "Pickaxe Upgrade: ";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 50, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
                upgradeText = "Unlocks " + oreNames[upgradeRequirements[unlocked_id].x - 1] + " pickaxe";
                text_renderer.draw_text(upgradeText, mouse_x + 20, mouse_y + 100, 0.75f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
        }

    }

}

void draw_ore_amounts(text_renderer& text_renderer, ore_icon_renderer& ore_icon_renderer, glm::vec2 viewport_size, unsigned int block_size, glm::vec2 offset, Inventory& inventory) {
    const std::vector<bool>& oreUnlocked = inventory.get_unlocked();
    const std::vector<int>& oreAmounts = inventory.get_ore_counts();

    for (int i = 0; i < oreUnlocked.size(); ++i) {
        if (oreUnlocked[i]) {

            glm::vec2 iconPosition = offset + glm::vec2(0, i * (block_size / 2 + 5)); // Adjust the vertical spacing as needed
            
            ore_icon_renderer.draw_ore_icon({iconPosition, glm::vec2(block_size / 2), 0}, i);
            std::string oreAmountText = std::to_string(oreAmounts[i]);
            glm::vec2 textPosition = iconPosition + glm::vec2(block_size / 2 + 5, block_size / 2 - 5);
            text_renderer.draw_text(oreAmountText, textPosition.x, textPosition.y, 1.0f, glm::vec3(1.0f, 1.0f, 1.0f), viewport_size.x, viewport_size.y);
        }
    }
}

void draw_pickaxe(pickaxe_renderer& pickaxe_renderer, 
                        int mouse_x,
                        int mouse_y, 
                        unsigned int block_size,
                        int pickaxe_id,
                        float rotation) {

    glm::vec2 size = glm::vec2(block_size * 1.5f); // Adjust the size of the pickaxe as needed
    pickaxe_renderer.draw_pickaxe(glm::vec2(mouse_x - block_size / 2, mouse_y - block_size / 2 ), size, rotation, pickaxe_id);
}

void draw_highlight(highlight_renderer& highlight_renderer, 
                        int collumn,
                        int row, 
                        unsigned int block_size) {

    glm::vec2 size = glm::vec2(block_size);
    highlight_renderer.draw_highlight(glm::vec2(collumn * block_size, row * block_size), size, 0);
}
    