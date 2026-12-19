#include "engine/engine.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/time.h"
#include "engine/input/input_router.h"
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

Engine::Engine(EngineConfig config)
    : config(std::move(config)), sceneManager(*this) {
  this->addService<Window>(this->config.windowWidth, this->config.windowHeight,
                           this->config.title);
  this->addService<RenderService>(this->config.assetRoot);
  this->addService<AssetManager>(this->config.assetRoot);
  this->addService<InputRouter>();
  this->addService<Time>();
  this->addService<AudioManager>(std::move(this->config.audioBackendFactory));
}

Engine::~Engine() = default;

InputRouter &Engine::getInputRouter() {
  return *this->getService<InputRouter>();
}

RenderService &Engine::getRenderService() {
  return *this->getService<RenderService>();
}

AssetManager &Engine::getAssetManager() {
  return *this->getService<AssetManager>();
}

int Engine::run() {
  if (!this->services.initialize())
    return 1;

  Window *window = this->getService<Window>();
  RenderService *render = this->getService<RenderService>();
  InputRouter *input = this->getService<InputRouter>();
  Time *time = this->getService<Time>();
  AudioManager *audio = this->getService<AudioManager>();

  if (window == nullptr || render == nullptr || input == nullptr ||
      time == nullptr || audio == nullptr) {
    this->services.shutdown();
    return 1;
  }

  this->onStartup();

  if (this->sceneManager.getActiveScene() == nullptr) {
    std::fprintf(stderr, "当前场景为空\n");
    this->services.shutdown();
    return 1;
  }

  time->tick(nowSeconds());

  int exitCode = 0;

  while (!window->shouldClose()) {
    window->pollEvents();
    input->update();

    time->tick(nowSeconds());

    while (time->consumeFixedStep()) {
      Scene *scene = this->sceneManager.getActiveScene();
      if (scene == nullptr)
        continue;

      const double delta = time->getFixedDelta();
      scene->update(delta);
      scene->getPhysicsSpace().step(static_cast<float>(delta));
      scene->postPhysics(delta);
    }

    audio->update();

    const RenderFrame frame{time->getDelta(), time->getAlpha()};

    this->sceneManager.update(frame.frameDelta);

    Scene *scene = this->sceneManager.getActiveScene();

    render->beginFrame();

    if (scene != nullptr) {
      scene->present(frame);
      render->render(scene->getRenderSpace(), frame);
    }

    render->endFrame(this->sceneManager.getSceneFadeAlpha());

    window->swapBuffers();
  }

  this->sceneManager.stop();
  this->onShutdown();
  this->services.shutdown();

  return exitCode;
}

void Engine::quit() {
  Window *window = this->getService<Window>();
  if (window != nullptr)
    window->requestClose();
}
