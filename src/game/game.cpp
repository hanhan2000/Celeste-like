#include "game.h"

#include "engine/core/viewport.h"
#include "engine/input/mapping.h"
#include "engine/render/paint.h"
#include "engine/render/render_frame.h"
#include "engine/render/renderer.h"
#include "game/asset/map_asset.h"
#include "game/map/map.h"
#include "game/scene/scene.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <glad/gl.h>
#include <string>

Game::Game() : assetMananger(CELESTE_ASSET_DIR) {
  this->window.createWindow(800, 600, "Celeste-like");

  this->inputController =
      new InputController(this->window.getHandle(), new InputMapping());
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
  GameScene scene(this->assetMananger, map);

  scene.open();
  scene.getMap().getPlayer().bind(*this->inputController);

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

    RenderFrame frame{this->time.getDelta(), this->time.getAlpha()};

    scene.present(frame);
    scene.render(paint);
    paint.pop();

    renderer.flush();
    this->gameViewport->unbind();

    this->window.swapBuffers();
  }

  renderer.destroy();
}
