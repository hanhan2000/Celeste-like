#include "engine/scene/scene_layer_stack.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/canvas_space.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer_context.h"

#include <algorithm>
#include <utility>

namespace celeste::scene {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr int UI_LAYER = 1;
constexpr int UI_ORDER = 0;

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

struct SceneLayerStack::PendingOperation {
  enum class Kind {
    Push,
    Replace,
    Remove,
    Pop,
  };

  Kind kind = Kind::Pop;
  std::unique_ptr<LayerInstance> instance;
  SceneLayer *target = nullptr;
};

SceneLayerStack::SceneLayerStack(Scene &scene, SceneContext &context)
    : scene(scene), inputRouter(context.getInputRouter()),
      assetManager(context.getAssets().getManager()) {
  CanvasSpace &uiSpace = this->scene.getUiLayer().getCanvasSpace();

  this->canvasItem = std::make_unique<SceneLayerStackCanvasItem>(*this);
  this->canvasItem->attach(uiSpace);
}

SceneLayerStack::~SceneLayerStack() {
  for (auto it = this->layers.rbegin(); it != this->layers.rend(); ++it) {
    LayerInstance *instance = it->get();
    if (instance == nullptr || instance->layer == nullptr)
      continue;

    this->inputRouter.removeContext(*instance->input);
    instance->layer->onExit();
  }
  this->pending.reset();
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
  if (instance == nullptr || instance->layer == nullptr)
    return;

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

  this->inputRouter.removeContext(*top->input);
  top->layer->onExit();
}

bool SceneLayerStack::push(SceneLayerFactory factory) {
  if (this->pending != nullptr || !factory)
    return false;

  std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
  if (instance == nullptr)
    return false;

  auto operation = std::make_unique<PendingOperation>();
  operation->kind = PendingOperation::Kind::Push;
  operation->instance = std::move(instance);
  this->pending = std::move(operation);
  return true;
}

bool SceneLayerStack::replace(SceneLayerFactory factory) {
  if (this->pending != nullptr || this->layers.empty() || !factory)
    return false;

  std::unique_ptr<LayerInstance> instance = this->createInstance(factory);
  if (instance == nullptr)
    return false;

  this->inputRouter.removeContext(*this->layers.back()->input);

  auto operation = std::make_unique<PendingOperation>();
  operation->kind = PendingOperation::Kind::Replace;
  operation->instance = std::move(instance);
  this->pending = std::move(operation);
  return true;
}

bool SceneLayerStack::pop() {
  if (this->pending != nullptr || this->layers.empty())
    return false;

  this->inputRouter.removeContext(*this->layers.back()->input);

  auto operation = std::make_unique<PendingOperation>();
  operation->kind = PendingOperation::Kind::Pop;
  this->pending = std::move(operation);
  return true;
}

bool SceneLayerStack::remove(SceneLayer *layer) {
  if (this->pending != nullptr || layer == nullptr)
    return false;

  const auto it = std::find_if(
      this->layers.begin(), this->layers.end(),
      [layer](const std::unique_ptr<LayerInstance> &instance) {
        return instance != nullptr && instance->layer.get() == layer;
      });
  if (it == this->layers.end())
    return false;

  auto operation = std::make_unique<PendingOperation>();
  operation->kind = PendingOperation::Kind::Remove;
  operation->target = layer;
  this->pending = std::move(operation);
  return true;
}

void SceneLayerStack::commit() {
  if (this->pending == nullptr)
    return;

  std::unique_ptr<PendingOperation> operation = std::move(this->pending);
  switch (operation->kind) {
  case PendingOperation::Kind::Push:
    this->activate(std::move(operation->instance));
    break;
  case PendingOperation::Kind::Replace:
    this->removeTop();
    this->activate(std::move(operation->instance));
    break;
  case PendingOperation::Kind::Remove: {
    const auto it = std::find_if(
        this->layers.begin(), this->layers.end(),
        [&operation](const std::unique_ptr<LayerInstance> &instance) {
          return instance != nullptr &&
                 instance->layer.get() == operation->target;
        });
    if (it == this->layers.end())
      break;

    std::unique_ptr<LayerInstance> instance = std::move(*it);
    this->inputRouter.removeContext(*instance->input);
    instance->layer->onExit();
    this->layers.erase(it);
    break;
  }
  case PendingOperation::Kind::Pop:
    this->removeTop();
    break;
  }
}

void SceneLayerStack::update(double dt, bool paused,
                             ProcessMode inheritedMode) {
  this->commit();

  for (std::size_t i = 0; i < this->layers.size(); i++) {
    const auto &instance = this->layers[i];
    if (instance == nullptr || instance->layer == nullptr)
      continue;
    const bool top = i + 1 == this->layers.size();
    if (!top && !instance->layer->isExiting())
      continue;

    const ProcessMode mode = resolveProcessMode(
        instance->layer->getProcessMode(), inheritedMode);
    if (!allowsProcess(mode, paused))
      continue;

    instance->layer->update(dt);
  }

  this->commit();
}

void SceneLayerStack::draw(Canvas2D &canvas) const {
  for (const auto &instance : this->layers) {
    if (instance != nullptr && instance->layer != nullptr)
      instance->layer->draw(canvas);
  }
}

} // namespace celeste::scene
