#pragma once

#include "engine/input/input_router.h"
#include "engine/scene/scene_layer.h"

#include <functional>
#include <memory>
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

  struct PendingOperation;

  Scene &scene;
  input::InputRouter &inputRouter;
  asset::AssetManager &assetManager;

  std::vector<std::unique_ptr<LayerInstance>> layers;
  std::unique_ptr<render::CanvasItem> canvasItem;
  std::unique_ptr<PendingOperation> pending;

  std::unique_ptr<LayerInstance>
  createInstance(const SceneLayerFactory &factory);
  void activate(std::unique_ptr<LayerInstance> instance);
  void removeTop();
  void draw(render::Canvas2D &canvas) const;

public:
  SceneLayerStack(Scene &scene, SceneContext &context);
  ~SceneLayerStack();

  SceneLayerStack(const SceneLayerStack &) = delete;
  SceneLayerStack &operator=(const SceneLayerStack &) = delete;

  Scene &getScene() const { return this->scene; }

  // 创建并加载新层，在下一个安全提交点压入栈顶。
  bool push(SceneLayerFactory factory);

  // 创建并加载新层，在下一个安全提交点替换当前栈顶层。
  bool replace(SceneLayerFactory factory);

  // 在下一个安全提交点移除指定层（不要求是栈顶，用于退场层与入场层重叠）。
  bool remove(SceneLayer *layer);

  // 在下一个安全提交点弹出栈顶层。
  bool pop();

  // 仅在场景回调之外调用，应用待处理的层操作。
  void commit();

  void update(double dt, bool paused, ProcessMode inheritedMode);
};

} // namespace celeste::scene
