#include "engine/engine.h"

#include "engine/render/paint.h"
#include "engine/render/render_frame.h"

#include <chrono>
#include <cstdio>
#include <utility>

namespace {

double nowSeconds() {
  const auto now = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(now.time_since_epoch()).count();
}

} // namespace

Engine::Engine(EngineConfig config)
    : config(std::move(config)), assetManager(this->config.assetRoot),
      inputController(this->window),
      gameViewport(std::make_unique<SimpleTargetViewport>()) {}

Engine::~Engine() {
  this->scene.reset();
  this->renderer.destroy();
}

int Engine::run() {
  if (!this->window.createWindow(this->config.windowWidth,
                                 this->config.windowHeight, this->config.title))
    return 1;

  if (!this->renderer.create(this->config.assetRoot + "/shaders/component.vert",
                             this->config.assetRoot +
                                 "/shaders/component.frag")) {
    std::fprintf(stderr, "渲染器初始化失败\n");
    return 1;
  }

  if (!this->gameViewport->init(this->config.viewport, this->window,
                                this->renderer))
    return 1;

  if (!this->services.initialize())
    return 1;

  this->onStartup();

  if (this->scene == nullptr) {
    std::fprintf(stderr, "当前场景为空\n");
    this->services.shutdown();
    return 1;
  }

  if (!this->scene->initializeServices()) {
    this->scene.reset();
    this->services.shutdown();
    return 1;
  }

  this->scene->open();

  this->time.tick(nowSeconds());

  while (!this->window.shouldClose()) {
    this->window.pollEvents();
    this->inputController.update();

    this->time.tick(nowSeconds());
    while (this->time.consumeFixedStep())
      this->scene->update(this->time.getFixedDelta());

    this->gameViewport->bind();

    Paint paint(this->renderer, *this->gameViewport);
    RenderFrame frame{this->time.getDelta(), this->time.getAlpha()};

    this->scene->present(frame);
    this->scene->render(paint);
    paint.pop();

    this->renderer.flush();
    this->gameViewport->unbind();

    this->window.swapBuffers();
  }

  this->scene.reset();
  this->onShutdown();
  this->services.shutdown();
  this->renderer.destroy();

  return 0;
}

Scene *Engine::getScene() { return this->scene.get(); }

void Engine::setScene(std::unique_ptr<Scene> scene) {
  this->scene = std::move(scene);

  if (this->scene != nullptr)
    this->scene->engine = this;
}

AssetManager &Engine::getAssetManager() { return this->assetManager; }

InputController &Engine::getInputController() { return this->inputController; }
