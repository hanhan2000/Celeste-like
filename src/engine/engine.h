#pragma once

#include "engine/audio/audio_backend.h"
#include "engine/scenes/scene.h"
#include "engine/service/service_host.h"

#include <memory>
#include <string>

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

  std::unique_ptr<Scene> scene;
  std::unique_ptr<Scene> pendingScene;

  bool activateScene(std::unique_ptr<Scene> scene);
  bool applyPendingScene();

public:
  explicit Engine(EngineConfig config);
  virtual ~Engine();

  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  int run();

  Scene *getScene();

  void changeScene(std::unique_ptr<Scene> scene);
  void quit();

  template <typename T>
  T *getService() {
    return this->services.get<T>();
  }

protected:
  virtual void onStartup() {}
  virtual void onShutdown() {}

  void setScene(std::unique_ptr<Scene> scene);

  template <typename T, typename... Args>
  T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};
