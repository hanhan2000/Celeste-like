#include "game.h"

#include "asset/map_asset.h"
#include "asset/texture.h"
#include "entity/player.h"
#include "input/mapping.h"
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

  InputMapping *mapping = new InputMapping();

  mapping->bind(KeyCode::KEY_W, []() { std::printf("Hello World\n"); });

  this->inputController =
      new InputController(this->window.getHandle(), mapping);
}

void Game::run() {
  const std::string assetDir = CELESTE_ASSET_DIR;

  Renderer renderer;
  if (!renderer.create(assetDir + "/shaders/component.vert",
                       assetDir + "/shaders/component.frag")) {
    std::fprintf(stderr, "渲染器初始化失败\n");
    return;
  }

  MapAsset *map = this->assetMananger.get<MapAsset>("map/0-Intro.bin");
  if (map == nullptr)
    return;

  Texture *snow =
      this->assetMananger.get<Texture>("tilesets/foreground_3_snow.png");

  Player player(&this->assetMananger);

  while (!this->window.shouldClose()) {
    this->window.pollEvents();

    this->inputController->update();

    GLFWwindow *handle = glfwGetCurrentContext();
    int fbw = 0;
    int fbh = 0;
    glfwGetFramebufferSize(handle, &fbw, &fbh);

    const int LOGICAL_WDITH = 320;
    const int LOGICAL_HEIGHT = 180;
    this->windowFrame.bind();
    renderer.begin(LOGICAL_WDITH, LOGICAL_HEIGHT);

    // const Level &room = map->getLevels().front();
    const Level &room = map->getLevels().at(1);

    const float cameraX = 0.0f;
    const float cameraY = 0.0f;

    Paint paint(renderer);
    // paint.push(-static_cast<float>(room.x), -static_cast<float>(room.y));

    paint.push(-cameraX, -cameraY);

    for (int row = 0; row < room.rows; ++row) {
      for (int col = 0; col < room.cols; ++col) {
        const char cell =
            room.cells[static_cast<size_t>(row) * room.cols + col];

        if (cell == '0')
          continue;

        // const float px = static_cast<float>(col) * 8.0f;
        // const float py = static_cast<float>(row) * 8.0f;
        const float px =
            static_cast<float>(room.x) + static_cast<float>(col) * 8.0f;
        const float py =
            static_cast<float>(room.y) + static_cast<float>(row) * 8.0f;

        if (cell == '1')
          paint.drawRect(px, py, 8.0f, 8.0f, 0.30f, 0.50f, 0.85f, 1.0f);
        else if (cell == '3')
          paint.drawRect(px, py, 8.0f, 8.0f, 0.35f, 0.85f, 0.45f, 1.0f);
        else
          paint.drawRect(px, py, 8.0f, 8.0f, 0.90f, 0.70f, 0.30f, 1.0f);
      }
    }

    paint.pop();

    player.draw(paint);

    renderer.flush();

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
