#include "engine/engine.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/time.h"
#include "engine/input/controller.h"
#include "engine/render/paint.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_service.h"
#include "engine/window/window.h"

#include <chrono>
#include <cstdio>
#include <utility>

namespace {

double nowSeconds() {
  const auto now = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(now.time_since_epoch()).count();
}

} // namespace

Engine::Engine(EngineConfig config) : config(std::move(config)) {
  this->addService<Window>(this->config.windowWidth, this->config.windowHeight,
                           this->config.title);
  this->addService<RenderService>(this->config.assetRoot,
                                  this->config.viewport);
  this->addService<AssetManager>(this->config.assetRoot);
  this->addService<InputController>();
  this->addService<Time>();
  this->addService<AudioManager>(std::move(this->config.audioBackendFactory));
}

Engine::~Engine() { this->scene.reset(); }

int Engine::run() {
  if (!this->services.initialize())
    return 1;

  Window *window = this->getService<Window>();
  RenderService *render = this->getService<RenderService>();
  InputController *input = this->getService<InputController>();
  Time *time = this->getService<Time>();
  AudioManager *audio = this->getService<AudioManager>();

  if (window == nullptr || render == nullptr || input == nullptr ||
      time == nullptr || audio == nullptr) {
    this->services.shutdown();
    return 1;
  }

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

  time->tick(nowSeconds());

  while (!window->shouldClose()) {
    window->pollEvents();
    input->update();

    time->tick(nowSeconds());

    while (time->consumeFixedStep())
      this->scene->update(time->getFixedDelta());

    audio->update();

    render->beginFrame();

    Paint paint(render->getRenderer(), render->getViewport());
    RenderFrame frame{time->getDelta(), time->getAlpha()};

    this->scene->present(frame);
    this->scene->render(paint);
    paint.pop();

    render->endFrame();

    window->swapBuffers();
  }

  this->scene.reset();
  this->onShutdown();
  this->services.shutdown();

  return 0;
}

Scene *Engine::getScene() { return this->scene.get(); }

void Engine::setScene(std::unique_ptr<Scene> scene) {
  this->scene = std::move(scene);

  if (this->scene != nullptr) {
    this->scene->engine = this;
    this->scene->services.setParent(&this->services);
  }
}
