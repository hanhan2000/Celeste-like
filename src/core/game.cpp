#include "game.h"

// #include "../component/component.h"
// #include "../entity/player.h"
#include "asset/texture.h"
#include "render/paint.h"
#include "render/renderer.h"

#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <glad/gl.h>
#include <string>

Game::Game() : assetMananger(CELESTE_ASSET_DIR) {
  this->window.createWindow(800, 600, "Celeste-like");
  this->windowFrame.create(320, 180);
}

void Game::run() {
  const std::string assetDir = CELESTE_ASSET_DIR;

  Renderer renderer;
  if (!renderer.create(assetDir + "/shaders/component.vert",
                       assetDir + "/shaders/component.frag")) {
    std::fprintf(stderr, "渲染器初始化失败\n");
    return;
  }

  int x = 20, y = 20;

  // Player player;
  while (!this->window.shouldClose()) {
    this->window.pollEvents();

    GLFWwindow *handle = glfwGetCurrentContext();
    int fbw = 0;
    int fbh = 0;
    glfwGetFramebufferSize(handle, &fbw, &fbh);

    const int LOGICAL_WDITH = 320;
    const int LOGICAL_HEIGHT = 180;
    this->windowFrame.bind();
    renderer.begin(LOGICAL_WDITH, LOGICAL_HEIGHT);

    // renderer.drawRect(0.0f, 0.0f, 60.0f, 40.0f, 0.90f, 0.30f, 0.30f, 1.0f);
    // renderer.drawRect(250.0f, 130.0f, 60.0f, 40.0f, 0.30f, 0.90f,
    // 0.30f, 1.0f);
    // std::string assetDir = CELESTE_ASSET_DIR;
    // Texture texture;
    // texture.load(assetDir + "/entity/player/idle/0000.png");
    //
    // TextureComponent textureComponent(50.0f, 50.0f, &texture, 0.0f, 0.0f);
    // textureComponent.draw(&renderer);
    //
    // renderer.flush();

    // Player 渲染尝试
    // player.draw(&renderer);
    // renderer.flush();

    Texture *texture = this->assetMananger.get<Texture>(
        "2cf4ba2f-cc11-4c1a-b333-b28e955884a2.png");

    Paint paint(renderer);
    paint.draw(texture->getId(), 20, 20, texture->getWidth(),
               texture->getHeight(), 1.0f, 1.0f, 1.0f, 1.0f);

    this->windowFrame.unbind();
    renderer.begin(fbw, fbh);

    const float scaleX = static_cast<float>(fbw) / LOGICAL_WDITH;
    const float scaleY = static_cast<float>(fbh) / LOGICAL_HEIGHT;
    float scale = scaleX < scaleY ? scaleX : scaleY;
    scale = std::floor(scale);
    if (scale < 1.0f)
      scale = 1.0f;

    const float drawWidth = LOGICAL_WDITH * scale;
    const float drawHeight = LOGICAL_HEIGHT * scale;

    renderer.drawFrame(this->windowFrame, (fbw - drawWidth) * 0.5f,
                       (fbh - drawHeight) * 0.5f, drawWidth, drawHeight);
    renderer.flush();

    if (glfwGetKey(handle, GLFW_KEY_ESCAPE) == GLFW_PRESS)
      glfwSetWindowShouldClose(handle, GLFW_TRUE);

    // 简单交互逻辑尝试
    // if (glfwGetKey(handle, GLFW_KEY_DOWN) == GLFW_PRESS)
    //   y++;
    // if (glfwGetKey(handle, GLFW_KEY_UP) == GLFW_PRESS)
    //   y--;
    // if (glfwGetKey(handle, GLFW_KEY_LEFT) == GLFW_PRESS)
    //   x--;
    // if (glfwGetKey(handle, GLFW_KEY_RIGHT) == GLFW_PRESS)
    //   x++;

    this->window.swapBuffers();
  }

  renderer.destroy();
}
