#include "engine/scene/scene_manager.h"

#include "engine/asset/asset_scope.h"
#include "engine/engine.h"
#include "engine/input/input_context.h"

#include <utility>

namespace celeste::scene {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

SceneManager::SceneManager(Engine &engine) : engine(engine) {}

SceneManager::~SceneManager() { this->stop(); }

std::unique_ptr<SceneManager::SceneInstance>
SceneManager::createInstance(const SceneFactory &factory) {
  if (factory == nullptr)
    return nullptr;

  std::unique_ptr<Scene> scene = factory();
  if (scene == nullptr)
    return nullptr;

  auto instance = std::make_unique<SceneInstance>();
  instance->assets =
      std::make_unique<AssetScope>(this->engine.getAssetManager());
  instance->input = std::make_unique<InputContext>();
  instance->context = std::make_unique<SceneContext>(
      this->engine.getServices(), *this, this->engine.getInputRouter(),
      *instance->input, *instance->assets, [this] { this->engine.quit(); });

  if (!scene->prepare(*instance->context))
    return nullptr;
  if (!scene->onLoad(*instance->context))
    return nullptr;

  instance->scene = std::move(scene);
  return instance;
}

void SceneManager::destroyInstance(std::unique_ptr<SceneInstance> instance) {
  if (instance == nullptr || instance->scene == nullptr)
    return;

  if (instance->active) {
    this->engine.getInputRouter().removeContext(*instance->input);
    instance->scene->onExit();
  }
  instance->scene->onUnload();
}

void SceneManager::activate(std::unique_ptr<SceneInstance> instance) {
  this->engine.getInputRouter().pushContext(*instance->input, true);
  instance->active = true;
  instance->scene->onEnter();

  this->current = std::move(instance);
}

bool SceneManager::start(SceneFactory factory) {
  if (this->preparing || this->current != nullptr || this->pending != nullptr ||
      !factory)
    return false;

  this->preparing = true;
  std::unique_ptr<SceneInstance> instance = this->createInstance(factory);
  this->preparing = false;

  if (instance == nullptr)
    return false;

  this->activate(std::move(instance));
  return true;
}

void SceneManager::stop() {
  if (this->pending != nullptr) {
    this->pending->scene->onUnload();
    this->pending.reset();
  }

  this->destroyInstance(std::move(this->current));
  this->preparing = false;
}

bool SceneManager::requestChange(SceneFactory factory) {
  if (this->preparing || this->pending != nullptr || this->current == nullptr ||
      !factory)
    return false;

  this->preparing = true;
  std::unique_ptr<SceneInstance> next = this->createInstance(factory);
  this->preparing = false;

  if (next == nullptr)
    return false;

  this->engine.getInputRouter().removeContext(*this->current->input);
  this->pending = std::move(next);
  return true;
}

void SceneManager::commit() {
  if (this->pending == nullptr)
    return;

  std::unique_ptr<SceneInstance> next = std::move(this->pending);
  this->destroyInstance(std::move(this->current));
  this->activate(std::move(next));
}

void SceneManager::updateFixed(double fixedDt) {
  if (this->current == nullptr || this->pending != nullptr || this->paused)
    return;

  this->current->scene->updateFixed(fixedDt);
}

void SceneManager::updateFrame(const core::FrameInfo &frame) {
  if (this->current == nullptr || this->pending != nullptr)
    return;

  this->current->scene->updateFrame(frame);
}

void SceneManager::setPaused(bool value) {
  this->paused = value;
}

bool SceneManager::isPaused() const {
  return this->paused;
}

void SceneManager::buildFrame(const core::FrameInfo &frame,
                              RenderFramePacket &packet) {
  if (this->current != nullptr)
    this->current->scene->buildFrame(frame, packet);
}

Scene *SceneManager::getActiveScene() const {
  return this->current != nullptr ? this->current->scene.get() : nullptr;
}

} // namespace celeste::scene
