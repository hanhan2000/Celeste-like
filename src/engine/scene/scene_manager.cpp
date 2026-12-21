#include "engine/scene/scene_manager.h"

#include "engine/asset/asset_scope.h"
#include "engine/engine.h"
#include "engine/input/input_context.h"
#include "engine/render/render_service.h"

#include <utility>

namespace celeste::scene {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr int FRAME_OVERLAY_LAYER = 1000;

} // namespace

SceneManager::SceneManager(Engine &engine) : engine(engine) {
  this->fade = std::make_unique<FadeTransition>(this->frameOverlaySpace,
                                                FRAME_OVERLAY_LAYER, 0);
}

SceneManager::~SceneManager() {
  this->destroyInstance(std::move(this->current));
}

std::unique_ptr<SceneManager::SceneInstance>
SceneManager::createInstance(const SceneFactory &factory,
                             const RenderPresentation &presentation) {
  std::unique_ptr<Scene> scene = factory();
  if (scene == nullptr)
    return nullptr;

  auto instance = std::make_unique<SceneInstance>();
  instance->presentation = presentation;
  instance->assets =
      std::make_unique<AssetScope>(this->engine.getAssetManager());
  instance->input = std::make_unique<InputContext>();
  instance->context = std::make_unique<SceneContext>(
      this->engine.getServices(), *this, this->engine.getInputRouter(),
      *instance->input, *instance->assets, instance->presentation,
      [this] { this->engine.quit(); });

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
    instance->scene->onExit();
    this->engine.getInputRouter().removeContext(*instance->input);
  }
  instance->scene->onUnload();
}

void SceneManager::activate(std::unique_ptr<SceneInstance> instance) {
  this->engine.getInputRouter().pushContext(*instance->input, true);
  instance->scene->onEnter();
  instance->active = true;

  this->current = std::move(instance);
}

bool SceneManager::start(const RenderPresentation &presentation,
                         SceneFactory factory) {
  if (this->current != nullptr || this->phase != Phase::Idle)
    return false;

  std::unique_ptr<SceneInstance> instance =
      this->createInstance(factory, presentation);
  if (instance == nullptr)
    return false;

  if (!this->engine.getRenderService().setPresentation(
          instance->presentation)) {
    this->destroyInstance(std::move(instance));
    return false;
  }

  const int fadeWidth = presentation.screen ? presentation.screen->width
                                            : presentation.world.width;
  const int fadeHeight = presentation.screen ? presentation.screen->height
                                             : presentation.world.height;
  this->fade->setViewportSize(fadeWidth, fadeHeight);
  this->fade->snapTo(0.0f);
  this->activate(std::move(instance));
  return true;
}

void SceneManager::stop() {
  this->pendingFactory = nullptr;
  this->pendingPresentation.reset();
  this->phase = Phase::Idle;
  this->fade->snapTo(0.0f);
  this->inputLock.reset();
  this->destroyInstance(std::move(this->current));
}

bool SceneManager::requestChange(const RenderPresentation &presentation,
                                 SceneFactory factory,
                                 SceneTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->current == nullptr || !factory)
    return false;

  this->pendingFactory = std::move(factory);
  this->pendingPresentation = presentation;
  this->transitionSpec = transition;
  this->phase = Phase::FadingOut;

  this->inputLock.emplace(this->engine.getInputRouter().lock());
  this->fade->fadeTo(1.0f, transition.fadeOutSeconds);
  return true;
}

void SceneManager::update(float frameDelta) {
  if (this->phase == Phase::Idle)
    return;

  this->fade->update(frameDelta);

  if (this->phase == Phase::FadingOut) {
    if (this->fade->isRunning())
      return;

    std::unique_ptr<SceneInstance> next = nullptr;
    if (this->pendingPresentation.has_value() && this->pendingFactory)
      next = this->createInstance(this->pendingFactory,
                                  *this->pendingPresentation);
    this->pendingFactory = nullptr;
    this->pendingPresentation.reset();

    if (next == nullptr) {
      this->phase = Phase::FadingIn;
      this->fade->fadeTo(0.0f, this->transitionSpec.fadeInSeconds);
      return;
    }

    if (!this->engine.getRenderService().setPresentation(next->presentation)) {
      if (this->current != nullptr)
        this->engine.getRenderService().setPresentation(
            this->current->presentation);
      this->destroyInstance(std::move(next));
      this->phase = Phase::FadingIn;
      this->fade->fadeTo(0.0f, this->transitionSpec.fadeInSeconds);
      return;
    }

    const RenderPresentation &nextPresentation = next->presentation;
    const int fadeWidth = nextPresentation.screen
                              ? nextPresentation.screen->width
                              : nextPresentation.world.width;
    const int fadeHeight = nextPresentation.screen
                               ? nextPresentation.screen->height
                               : nextPresentation.world.height;
    this->fade->setViewportSize(fadeWidth, fadeHeight);
    this->destroyInstance(std::move(this->current));
    this->activate(std::move(next));

    this->phase = Phase::FadingIn;
    this->fade->fadeTo(0.0f, this->transitionSpec.fadeInSeconds);
    return;
  }

  if (!this->fade->isRunning()) {
    this->phase = Phase::Idle;
    this->inputLock.reset();
  }
}

Scene *SceneManager::getActiveScene() const {
  return this->current != nullptr ? this->current->scene.get() : nullptr;
}

} // namespace celeste::scene
