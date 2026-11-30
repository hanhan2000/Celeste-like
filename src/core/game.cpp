#include "game.h"

#include "../gfx/shader.h"
#include "../gfx/texture.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <glad/gl.h>
#include <string>

Game::Game() {
  Window window;
  window.createWindow(800, 600, "Celeste-like");

  this->window = window;
}

void Game::run() {
  const std::string assetDir = CELESTE_ASSET_DIR;

  Shader shader;
  if (!shader.load(assetDir + "/shaders/sprite.vert",
                   assetDir + "/shaders/sprite.frag")) {
    std::fprintf(stderr, "着色器加载失败\n");
    return;
  }

  Texture texture;
  if (!texture.load(assetDir + "/2cf4ba2f-cc11-4c1a-b333-b28e955884a2.png")) {
    std::fprintf(stderr, "纹理加载失败\n");
    return;
  }

  const float vertices[] = {
      0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
      1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f,
  };

  const unsigned int indices[] = {0, 1, 2, 0, 2, 3};

  unsigned int vao = 0;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);

  unsigned int vbo = 0;
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  unsigned ebo = 0;
  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
               GL_STATIC_DRAW);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);

  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                        reinterpret_cast<const void *>(2 * sizeof(float)));
  glEnableVertexAttribArray(1);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  while (!this->window.shouldClose()) {
    this->window.pollEvents();

    GLFWwindow *handle = glfwGetCurrentContext();
    int fbw = 0;
    int fbh = 0;
    glfwGetFramebufferSize(handle, &fbw, &fbh);

    glViewport(0, 0, fbw, fbh);
    glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    shader.use();
    shader.setInt("uTexture", 0);
    shader.setVec2("uResolution", static_cast<float>(fbw),
                   static_cast<float>(fbh));
    shader.setVec4("uRect", 100.0f, 100.0f,
                   static_cast<float>(texture.getWidth()),
                   static_cast<float>(texture.getHeight()));

    texture.bind(0);
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

    if (glfwGetKey(handle, GLFW_KEY_ESCAPE) == GLFW_PRESS)
      glfwSetWindowShouldClose(handle, GLFW_TRUE);

    this->window.swapBuffers();
  }

  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteBuffers(1, &ebo);
  texture.destroy();
  shader.destroy();
  this->window.destroy();
}
