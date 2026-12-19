#pragma once

#include "engine/audio/audio_backend.h"
#include "engine/scenes/scene_manager.h"
#include "engine/service/service_host.h"

#include <string>

class AssetManager;
class InputRouter;
class RenderService;

struct EngineConfig {
  std::string title = "Engine";
  int windowWidth = 800;
  int windowHeight = 600;
  std::string assetRoot;

  AudioBackendFactory audioBackendFactory;
};

class Engine {
private:
  EngineConfig config;

  ServiceHost services;

  SceneManager sceneManager;

public:
  explicit Engine(EngineConfig config);
  virtual ~Engine();

  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  int run();

  SceneManager &getSceneManager() { return this->sceneManager; }

  ServiceHost &getServices() { return this->services; }

  InputRouter &getInputRouter();

  RenderService &getRenderService();

  AssetManager &getAssetManager();

  void quit();

  template <typename T> T *getService() { return this->services.get<T>(); }

protected:
  virtual void onStartup() {}
  virtual void onShutdown() {}

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};
