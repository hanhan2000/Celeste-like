#include "engine/scenes/scene_manager.h"

#include "engine/asset/asset_scope.h"
#include "engine/engine.h"
#include "engine/input/input_context.h"
#include "engine/render/render_service.h"

#include <algorithm>
#include <utility>

SceneManager::SceneManager(Engine &engine) : engine(engine) {}

SceneManager::~SceneManager() { this->releaseCurrent(); }

std::unique_ptr<SceneManager::SceneInstance>
SceneManager::createInstance(const SceneFactory &factory) {
  std::unique_ptr<Scene> scene = factory();
  if (scene == nullptr)
    return nullptr;

  auto instance = std::make_unique<SceneInstance>();
  instance->assets =
      std::make_unique<AssetScope>(this->engine.getAssetManager());
  instance->input = std::make_unique<InputContext>();
  instance->context = std::make_unique<SceneContext>(
      this->engine.getServices(), *this, this->engine.getInputRouter(),
      *instance->input, *instance->assets,
      [this] { this->engine.quit(); });

  if (!scene->prepare(*instance->context))
    return nullptr;
  if (!scene->onLoad(*instance->context))
    return nullptr;

  instance->scene = std::move(scene);
  return instance;
}

void SceneManager::activate(std::unique_ptr<SceneInstance> instance) {
  this->engine.getInputRouter().pushContext(*instance->input, true);
  instance->scene->onEnter();

  this->current = std::move(instance);
}

bool SceneManager::applyPresentation(Scene &scene) {
  RenderService &render = this->engine.getRenderService();
  if (!render.setViewportConfig(scene.getViewportConfig()))
    return false;

  render.setPipeline(scene.getRenderPipelineType());
  return true;
}

void SceneManager::releaseCurrent() {
  if (this->current == nullptr)
    return;

  this->current->scene->onExit();
  this->engine.getInputRouter().removeContext(*this->current->input);
  this->current->scene->onUnload();
  this->current.reset();
}

bool SceneManager::start(SceneFactory factory) {
  if (this->current != nullptr || this->phase != Phase::Idle)
    return false;

  std::unique_ptr<SceneInstance> instance =
      this->createInstance(factory);
  if (instance == nullptr)
    return false;

  if (!this->applyPresentation(*instance->scene))
    return false;

  this->fadeAlpha = 0.0f;
  this->activate(std::move(instance));
  return true;
}

void SceneManager::stop() {
  this->pendingFactory = nullptr;
  this->phase = Phase::Idle;
  this->phaseTime = 0.0f;
  this->fadeAlpha = 0.0f;
  this->inputLock.reset();
  this->releaseCurrent();
}

bool SceneManager::requestChange(SceneFactory factory,
                                 SceneTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->current == nullptr || !factory)
    return false;

  this->pendingFactory = std::move(factory);
  this->transition = transition;
  this->phase = Phase::FadingOut;
  this->phaseTime = 0.0f;
  this->fadeAlpha = 0.0f;

  this->inputLock.emplace(this->engine.getInputRouter().lock());
  return true;
}

void SceneManager::update(float frameDelta) {
  if (this->phase == Phase::Idle)
    return;

  if (this->phase == Phase::FadingOut) {
    this->phaseTime += frameDelta;

    const float duration = this->transition.fadeOutSeconds;
    this->fadeAlpha =
        duration > 0.0f ? std::min(1.0f, this->phaseTime / duration)
                        : 1.0f;

    if (this->fadeAlpha < 1.0f)
      return;

    std::unique_ptr<SceneInstance> next =
        this->createInstance(this->pendingFactory);
    this->pendingFactory = nullptr;

    if (next == nullptr) {
      this->phase = Phase::FadingIn;
      this->phaseTime = 0.0f;
      return;
    }

    if (!this->applyPresentation(*next->scene)) {
      if (this->current != nullptr)
        this->applyPresentation(*this->current->scene);
      this->phase = Phase::FadingIn;
      this->phaseTime = 0.0f;
      return;
    }

    this->releaseCurrent();
    this->activate(std::move(next));

    this->phase = Phase::FadingIn;
    this->phaseTime = 0.0f;
    return;
  }

  this->phaseTime += frameDelta;

  const float duration = this->transition.fadeInSeconds;
  const float progress =
      duration > 0.0f ? std::min(1.0f, this->phaseTime / duration)
                      : 1.0f;

  this->fadeAlpha = 1.0f - progress;

  if (progress >= 1.0f) {
    this->fadeAlpha = 0.0f;
    this->phase = Phase::Idle;
    this->inputLock.reset();
  }
}

Scene *SceneManager::getActiveScene() const {
  return this->current != nullptr ? this->current->scene.get() : nullptr;
}
