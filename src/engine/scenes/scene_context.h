#pragma once

#include <functional>
#include <utility>

class AssetScope;
class InputContext;
class InputRouter;
class SceneManager;
class ServiceHost;

class SceneContext {
private:
  ServiceHost &engineServices;
  SceneManager &sceneManager;
  InputRouter &inputRouter;
  InputContext &input;
  AssetScope &assets;
  std::function<void()> quitHandler;

public:
  SceneContext(ServiceHost &engineServices, SceneManager &sceneManager,
               InputRouter &inputRouter, InputContext &input,
               AssetScope &assets, std::function<void()> quitHandler)
      : engineServices(engineServices), sceneManager(sceneManager),
        inputRouter(inputRouter), input(input), assets(assets),
        quitHandler(std::move(quitHandler)) {}

  ServiceHost &getEngineServices() const { return this->engineServices; }
  SceneManager &getSceneManager() const { return this->sceneManager; }
  InputRouter &getInputRouter() const { return this->inputRouter; }
  InputContext &getInput() const { return this->input; }
  AssetScope &getAssets() const { return this->assets; }

  void quit() const {
    if (this->quitHandler != nullptr)
      this->quitHandler();
  }
};
