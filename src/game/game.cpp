#include "game.h"

#include "engine/asset/map_asset.h"
#include "engine/asset/texture.h"
#include "engine/core/viewport.h"
#include "engine/input/action.h"
#include "engine/input/mapping.h"
#include "engine/render/paint.h"
#include "engine/render/renderer.h"
#include "game/entity/player.h"
#include "game/scene/scene.h"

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
  mapping->bind(KeyCode::KEY_RIGHT, []() {

  });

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
  GameScene scene(
      this->assetMananger, map,
      this->assetMananger.get<Texture>("tilesets/foreground_8_rock.png"));

  scene.getPlayer()->bind(*this->inputController);
  scene.open();

  this->time.tick(glfwGetTime());

  if (!this->gameViewport->init({.width = 320,
                                 .height = 180,
                                 .useRenderTarget = true,
                                 .fit = ViewportConfig::Fit::INTEGER_SCALE},
                                this->window, renderer))
    return;

  while (!this->window.shouldClose()) {
    this->window.pollEvents();
    this->inputController->update();

    // static int frames = 0;
    // static float acc = 0.0f;
    // static int steps = 0;
    //
    // ++frames;
    // acc += this->time.getDelta();
    // steps += 0; // 把 while 循环里的步数攒到外面
    //
    // if (acc >= 1.0f) {
    //   std::printf("fps=%.1f\n", frames / acc);
    //   frames = 0;
    //   acc = 0.0f;
    // }

    this->time.tick(glfwGetTime());
    while (this->time.consumeFixedStep())
      scene.update(this->time.getFixedDelta());

    this->gameViewport->bind();

    Paint paint(renderer, *this->gameViewport);

    scene.present(this->time.getAlpha());
    scene.render(paint);
    paint.pop();

    renderer.flush();
    this->gameViewport->unbind();

    this->window.swapBuffers();
  }

  renderer.destroy();
}
