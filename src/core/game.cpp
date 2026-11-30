#include "game.h"

#include "../gfx/renderer.h"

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

  Renderer renderer;
  if (!renderer.create(assetDir + "/shaders/sprite.vert",
                       assetDir + "/shaders/sprite.frag")) {
    std::fprintf(stderr, "渲染器初始化失败\n");
    return;
  }

  while (!this->window.shouldClose()) {
    this->window.pollEvents();

    GLFWwindow *handle = glfwGetCurrentContext();
    int fbw = 0;
    int fbh = 0;
    glfwGetFramebufferSize(handle, &fbw, &fbh);

    renderer.begin(fbw, fbh);
    renderer.drawRect(100.0f, 100.0f, 200.0f, 120.0f, 0.30f, 0.55f, 0.95f,
                      1.0f);
    renderer.flush();

    if (glfwGetKey(handle, GLFW_KEY_ESCAPE) == GLFW_PRESS)
      glfwSetWindowShouldClose(handle, GLFW_TRUE);

    this->window.swapBuffers();
  }

  renderer.destroy();
  this->window.destroy();
}
