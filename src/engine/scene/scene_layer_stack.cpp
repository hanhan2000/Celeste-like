#include "engine/scene/scene_layer_stack.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_space.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer_context.h"

#include <utility>

namespace celeste::scene {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr int UI_LAYER = 1;
constexpr int UI_ORDER = 0;
constexpr int UI_FADE_ORDER = 1000;

} // namespace

class SceneLayerStackCanvasItem : public CanvasItem {
private:
  SceneLayerStack &stack;

public:
  explicit SceneLayerStackCanvasItem(SceneLayerStack &stack) : stack(stack) {
    this->setTopLevel(true);
    this->setLayer(UI_LAYER);
    this->setOrder(UI_ORDER);
  }

  void draw(Canvas2D &canvas) override { this->stack.draw(canvas); }
};

SceneLayerStack::SceneLayerStack(Scene &scene, SceneContext &context)
    : scene(scene), inputRouter(context.getInputRouter()),
      assetManager(context.getAssets().getManager()) {
  const RenderPresentation &presentation = context.getPresentation();
  RenderSpace &screenSpace = this->scene.getScreenSpace();

  this->canvasItem = std::make_unique<SceneLayerStackCanvasItem>(*this);
  this->canvasItem->attach(screenSpace);

  this->fade =
      std::make_unique<FadeTransition>(screenSpace, UI_LAYER, UI_FADE_ORDER);

  const int fadeWidth = presentation.screen ? presentation.screen->width
                                            : presentation.world.width;
  const int fadeHeight = presentation.screen ? presentation.screen->height
                                             : presentation.world.height;
  this->fade->setViewportSize(fadeWidth, fadeHeight);
}

SceneLayerStack::~SceneLayerStack() {
  for (auto it = this->layers.rbegin(); it != this->layers.rend(); ++it) {
    LayerInstance *instance = it->get();
    if (instance == nullptr || instance->layer == nullptr)
      continue;

    instance->layer->onExit();
    this->inputRouter.removeContext(*instance->input);
  }
  this->layers.clear();
}

std::unique_ptr<SceneLayerStack::LayerInstance>
SceneLayerStack::createInstance(const SceneLayerFactory &factory) {
  std::unique_ptr<SceneLayer> layer = factory();
  if (layer == nullptr)
    return nullptr;

  auto instance = std::make_unique<LayerInstance>();
  instance->assets = std::make_unique<AssetScope>(this->assetManager);
  instance->input = std::make_unique<InputContext>();
  instance->context = std::make_unique<SceneLayerContext>(
      *this, *instance->input, *instance->assets);

  if (!layer->onLoad(*instance->context))
    return nullptr;

  instance->layer = std::move(layer);
  return instance;
}

void SceneLayerStack::activate(std::unique_ptr<LayerInstance> instance) {
  SceneLayer &layer = *instance->layer;
  this->inputRouter.pushContext(*instance->input, true);
  this->layers.push_back(std::move(instance));
  layer.onEnter();
}

void SceneLayerStack::removeTop() {
  if (this->layers.empty())
    return;

  std::unique_ptr<LayerInstance> top = std::move(this->layers.back());
  this->layers.pop_back();

  top->layer->onExit();
  this->inputRouter.removeContext(*top->input);
}

bool SceneLayerStack::beginTransition(SceneTransitionSpec transition,
                                      std::function<void()> commit) {
  if (this->phase != Phase::Idle)
    return false;

  this->transition = transition;
  this->pendingCommit = std::move(commit);
  this->phase = Phase::FadingOut;
  this->inputLock.emplace(this->inputRouter.lock());
  this->fade->fadeTo(1.0f, transition.fadeOutSeconds);
  return true;
}

bool SceneLayerStack::push(SceneLayerFactory factory,
                           SceneTransitionSpec transition) {
  if (this->phase != Phase::Idle || !factory)
    return false;

  if (transition.fadeOutSeconds <= 0.0f && transition.fadeInSeconds <= 0.0f) {
    std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
    if (instance == nullptr)
      return false;

    this->activate(std::move(instance));
    return true;
  }

  return this->beginTransition(
      transition, [this, factory = std::move(factory)] {
        std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
        if (instance != nullptr)
          this->activate(std::move(instance));
      });
}

bool SceneLayerStack::replace(SceneLayerFactory factory,
                              SceneTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->layers.empty() || !factory)
    return false;

  if (transition.fadeOutSeconds <= 0.0f && transition.fadeInSeconds <= 0.0f) {
    std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
    if (instance == nullptr)
      return false;

    this->layers.back()->layer->onBeginExit();
    this->removeTop();
    this->activate(std::move(instance));
    return true;
  }

  const bool started =
      this->beginTransition(transition, [this, factory = std::move(factory)] {
        std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
        if (instance == nullptr) {
          if (!this->layers.empty())
            this->layers.back()->layer->onEnter();
          return;
        }

        this->removeTop();
        this->activate(std::move(instance));
      });
  if (!started)
    return false;

  this->layers.back()->layer->onBeginExit();
  return true;
}

bool SceneLayerStack::pop(SceneTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->layers.empty())
    return false;

  if (transition.fadeOutSeconds <= 0.0f && transition.fadeInSeconds <= 0.0f) {
    this->layers.back()->layer->onBeginExit();
    this->removeTop();
    return true;
  }

  const bool started =
      this->beginTransition(transition, [this] { this->removeTop(); });
  if (!started)
    return false;

  this->layers.back()->layer->onBeginExit();
  return true;
}

void SceneLayerStack::update(double dt) {
  if (!this->layers.empty())
    this->layers.back()->layer->update(dt);

  this->fade->update(static_cast<float>(dt));

  if (this->phase == Phase::FadingOut) {
    if (this->fade->isRunning())
      return;

    std::function<void()> commit = std::move(this->pendingCommit);
    this->pendingCommit = nullptr;
    if (commit != nullptr)
      commit();

    this->phase = Phase::FadingIn;
    this->fade->fadeTo(0.0f, this->transition.fadeInSeconds);
    return;
  }

  if (this->phase == Phase::FadingIn && !this->fade->isRunning()) {
    this->phase = Phase::Idle;
    this->inputLock.reset();
  }
}

void SceneLayerStack::draw(Canvas2D &canvas) const {
  for (const auto &instance : this->layers) {
    if (instance != nullptr && instance->layer != nullptr)
      instance->layer->draw(canvas);
  }
}

} // namespace celeste::scene
