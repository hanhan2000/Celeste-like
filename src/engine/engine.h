#pragma once

#include "engine/audio/audio_backend.h"
#include "engine/render/render_config.h"
#include "engine/scene/scene_manager.h"
#include "engine/service/service_host.h"

#include <string>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::input {
class InputRouter;
}

namespace celeste::render {
class RenderService;
}

namespace celeste {

struct EngineConfig {
  std::string title = "Engine";
  int windowWidth = 800;
  int windowHeight = 600;
  std::string assetRoot;
  float fixedUpdateDelta = 1.0f / 60.0f;
  rhi::Backend renderBackend = rhi::Backend::OpenGL;
  bool vsync = true;

  audio::AudioBackendFactory audioBackendFactory;
};

class Engine {
private:
  EngineConfig config;

  service::ServiceHost services;

  scene::SceneManager sceneManager;

public:
  explicit Engine(EngineConfig config);
  virtual ~Engine();

  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  int run();

  scene::SceneManager &getSceneManager() { return this->sceneManager; }

  service::ServiceHost &getServices() { return this->services; }

  input::InputRouter &getInputRouter();

  render::RenderService &getRenderService();

  asset::AssetManager &getAssetManager();

  void quit();

  template <typename T> T *getService() { return this->services.get<T>(); }

protected:
  virtual void onStartup() {}
  virtual void onShutdown() {}

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};

} // namespace celeste
