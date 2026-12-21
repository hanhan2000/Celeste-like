#pragma once

#include <functional>
#include <utility>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::input {
class InputContext;
class InputRouter;
}

namespace celeste::service {
class ServiceHost;
}

namespace celeste::scene {

class SceneManager;

class SceneContext {
private:
  service::ServiceHost &engineServices;
  SceneManager &sceneManager;
  input::InputRouter &inputRouter;
  input::InputContext &input;
  asset::AssetScope &assets;
  std::function<void()> quitHandler;

public:
  SceneContext(service::ServiceHost &engineServices, SceneManager &sceneManager,
               input::InputRouter &inputRouter, input::InputContext &input,
               asset::AssetScope &assets, std::function<void()> quitHandler)
      : engineServices(engineServices), sceneManager(sceneManager),
        inputRouter(inputRouter), input(input), assets(assets),
        quitHandler(std::move(quitHandler)) {}

  service::ServiceHost &getEngineServices() const {
    return this->engineServices;
  }
  SceneManager &getSceneManager() const { return this->sceneManager; }
  input::InputRouter &getInputRouter() const { return this->inputRouter; }
  input::InputContext &getInput() const { return this->input; }
  asset::AssetScope &getAssets() const { return this->assets; }

  void quit() const {
    if (this->quitHandler == nullptr)
      return;

    this->quitHandler();
  }
};

} // namespace celeste::scene
