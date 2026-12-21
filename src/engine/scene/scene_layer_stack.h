#pragma once

#include "engine/input/input_router.h"
#include "engine/scene/scene_layer.h"
#include "engine/scene/scene_transition.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace celeste::asset {
class AssetManager;
class AssetScope;
} // namespace celeste::asset

namespace celeste::render {
class Canvas2D;
class CanvasItem;
} // namespace celeste::render

namespace celeste::input {
class InputContext;
}

namespace celeste::scene {

class FadeTransition;
class Scene;
class SceneContext;
class SceneLayerContext;
class SceneLayerStackCanvasItem;

using SceneLayerFactory = std::function<std::unique_ptr<SceneLayer>()>;

class SceneLayerStack {
private:
  friend class SceneLayerStackCanvasItem;

  struct LayerInstance {
    std::unique_ptr<asset::AssetScope> assets;
    std::unique_ptr<input::InputContext> input;
    std::unique_ptr<SceneLayerContext> context;
    std::unique_ptr<SceneLayer> layer;
  };

  enum class Phase {
    Idle,
    FadingOut,
    FadingIn,
  };

  Scene &scene;
  input::InputRouter &inputRouter;
  asset::AssetManager &assetManager;

  std::vector<std::unique_ptr<LayerInstance>> layers;
  std::unique_ptr<render::CanvasItem> canvasItem;
  std::unique_ptr<FadeTransition> fade;
  SceneTransitionSpec transition;
  std::function<void()> pendingCommit;

  Phase phase = Phase::Idle;
  std::optional<input::InputRouter::Lock> inputLock;

  std::unique_ptr<LayerInstance>
  createInstance(const SceneLayerFactory &factory);
  void activate(std::unique_ptr<LayerInstance> instance);
  void removeTop();
  void draw(render::Canvas2D &canvas) const;
  bool beginTransition(SceneTransitionSpec transition,
                       std::function<void()> commit);

public:
  SceneLayerStack(Scene &scene, SceneContext &context);
  ~SceneLayerStack();

  SceneLayerStack(const SceneLayerStack &) = delete;
  SceneLayerStack &operator=(const SceneLayerStack &) = delete;

  bool push(SceneLayerFactory factory,
            SceneTransitionSpec transition = SceneTransitionSpec{0.0f, 0.0f});

  bool replace(SceneLayerFactory factory, SceneTransitionSpec transition = {});

  bool pop(SceneTransitionSpec transition = {});

  void update(double dt);
};

} // namespace celeste::scene
