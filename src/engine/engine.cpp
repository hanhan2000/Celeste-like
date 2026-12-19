#include "engine/engine.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/time.h"
#include "engine/input/controller.h"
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
  this->addService<RenderService>(this->config.assetRoot);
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

  if (!this->activateScene(std::move(this->scene))) {
    this->services.shutdown();
    return 1;
  }

  time->tick(nowSeconds());

  int exitCode = 0;

  while (!window->shouldClose()) {
    window->pollEvents();
    input->update();

    if (!this->applyPendingScene()) {
      exitCode = 1;
      break;
    }

    time->tick(nowSeconds());

    while (time->consumeFixedStep()) {
      const double delta = time->getFixedDelta();
      this->scene->update(delta);
      if (this->pendingScene != nullptr)
        break;

      this->scene->getPhysicsSpace().step(static_cast<float>(delta));
      this->scene->postPhysics(delta);
      if (this->pendingScene != nullptr)
        break;
    }

    if (!this->applyPendingScene()) {
      exitCode = 1;
      break;
    }

    audio->update();

    render->beginFrame();

    RenderFrame frame{time->getDelta(), time->getAlpha()};

    this->scene->present(frame);
    render->render(this->scene->getRenderSpace(), frame);

    render->endFrame();

    window->swapBuffers();
  }

  this->scene.reset();
  this->onShutdown();
  this->services.shutdown();

  return exitCode;
}

Scene *Engine::getScene() { return this->scene.get(); }

void Engine::setScene(std::unique_ptr<Scene> scene) {
  this->scene = std::move(scene);
}

void Engine::changeScene(std::unique_ptr<Scene> scene) {
  this->pendingScene = std::move(scene);
}

void Engine::quit() {
  Window *window = this->getService<Window>();
  if (window != nullptr)
    window->requestClose();
}

bool Engine::activateScene(std::unique_ptr<Scene> scene) {
  if (scene == nullptr)
    return false;

  RenderService *render = this->getService<RenderService>();
  if (render == nullptr)
    return false;

  if (!render->setViewportConfig(scene->getViewportConfig()))
    return false;

  render->setPipeline(scene->getRenderPipelineType());

  this->scene = std::move(scene);
  this->scene->engine = this;
  this->scene->services.setParent(&this->services);

  if (!this->scene->initializeServices()) {
    this->scene.reset();
    return false;
  }

  this->scene->open();
  return true;
}

bool Engine::applyPendingScene() {
  if (this->pendingScene == nullptr)
    return true;

  InputController *input = this->getService<InputController>();
  if (input != nullptr)
    input->getMapping().clear();

  return this->activateScene(std::move(this->pendingScene));
}
