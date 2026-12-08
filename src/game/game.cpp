#include "game.h"

#include "engine/asset/map_asset.h"
#include "engine/asset/texture.h"
#include "engine/entity/player.h"
#include "engine/input/mapping.h"
#include "engine/render/paint.h"
#include "engine/render/renderer.h"
#include "engine/scenes/scene.h"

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

  Player player(&this->assetMananger);
  MapAsset *map = this->assetMananger.get<MapAsset>("map/0-Intro.bin");
  GameScene scene(
      player, map,
      this->assetMananger.get<Texture>("tilesets/foreground_8_rock.png"));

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

    const float cameraX = 0.0f;
    const float cameraY = 0.0f;

    Paint paint(renderer);

    scene.update(paint);

    paint.pop();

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
