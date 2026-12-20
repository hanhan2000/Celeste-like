#pragma once

namespace celeste::render {
class Canvas2D;
}

namespace celeste::scene {

class SceneLayerContext;

class SceneLayer {
public:
  virtual ~SceneLayer() = default;

  SceneLayer(const SceneLayer &) = delete;
  SceneLayer &operator=(const SceneLayer &) = delete;

  virtual bool onLoad(SceneLayerContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onBeginExit() {}

  virtual void onExit() {}

  virtual void update(double dt) = 0;

  virtual void draw(render::Canvas2D &canvas) const = 0;

protected:
  SceneLayer() = default;
};

} // namespace celeste::scene
