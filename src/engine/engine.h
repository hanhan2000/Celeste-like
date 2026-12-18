#pragma once

#include "engine/asset/asset.h"
#include "engine/core/time.h"
#include "engine/core/viewport.h"
#include "engine/input/controller.h"
#include "engine/render/renderer.h"
#include "engine/scenes/scene.h"
#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <memory>
#include <string>

struct EngineConfig {
  std::string title = "Engine";

  int windowWidth = 1920;
  int windowHeight = 1080;

  std::string assetRoot;
  ViewportConfig viewport;
};

class Engine {
private:
  EngineConfig config;

  Window window;

  AssetManager assetManager;

  InputController inputController;

  Time time;

  Renderer renderer;

  std::unique_ptr<Viewport> gameViewport;

  ServiceHost services;

  std::unique_ptr<Scene> scene;

public:
  explicit Engine(EngineConfig config);
  virtual ~Engine();

  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  int run();

  Scene *getScene();

  template <typename T> T *getService() { return this->services.get<T>(); }

protected:
  virtual void onStartup() = 0;
  virtual void onShutdown() = 0;

  void setScene(std::unique_ptr<Scene> scene);

  AssetManager &getAssetManager();
  InputController &getInputController();

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};
