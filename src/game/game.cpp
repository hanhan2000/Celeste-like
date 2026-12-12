#include "game.h"

#include "engine/asset/map_asset.h"
#include "engine/asset/texture.h"
#include "engine/input/action.h"
#include "engine/input/mapping.h"
#include "engine/physics/physics.h"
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

  Player player(&this->assetMananger);
  MapAsset *map = this->assetMananger.get<MapAsset>("map/0-Intro.bin");
  GameScene scene(
      player, map,
      this->assetMananger.get<Texture>("tilesets/foreground_8_rock.png"));

  // Texture *texture =
  //     this->assetMananger.get<Texture>("atlases/GamePlay0/sheet.png");

  const Level &level = map->getLevels().at(1);

  // 先把地形打成 ASCII，挑一个靠谱的落点
  for (int row = 0; row < level.getRows(); ++row) {
    std::string line;
    for (int col = 0; col < level.getCols(); ++col)
      line += level.isSolid(col, row) ? '#' : '.';
    std::printf("%s\n", line.c_str());
  }

  Physics2D physics;
  physics.setTerrian(&level);

  physics.addBody(player.getBody());

  // Body2D body;
  // body.setMode(BodyMode::DYNAMIC);
  // body.setSize(Vec2(8.0f, 11.0f));
  // body.setPosition(Vec2(80.0f, 20.0f)); // 先随手放，看打印结果再调
  // physics.addBody(&body);

  float last = static_cast<float>(glfwGetTime());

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

    const float now = static_cast<float>(glfwGetTime());
    const float dt = std::min(now - last, 0.05f);
    last = now;

    physics.step(dt);

    scene.update(paint);

    // paint.drawRect(body.getPosition().getX(), body.getPosition().getY(),
    //                body.getSize().getX(), body.getSize().getY(), 1.0f, 0.0f,
    //                0.0f, 1.0f); // 红色方块 = body

    paint.pop();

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

    this->window.swapBuffers();
  }

  renderer.destroy();
}
