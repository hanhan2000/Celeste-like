#pragma once

#include "engine/scene/process_mode.h"

namespace celeste::render {
class Canvas2D;
}

namespace celeste::scene {

class SceneLayerContext;

class SceneLayer {
private:
  ProcessMode processMode = ProcessMode::Inherit;

public:
  virtual ~SceneLayer() = default;

  SceneLayer(const SceneLayer &) = delete;
  SceneLayer &operator=(const SceneLayer &) = delete;

  virtual bool onLoad(SceneLayerContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onExit() {}

  // 退场中的层被上层覆盖时仍需要 update（用于转场重叠）。
  virtual bool isExiting() const { return false; }

  virtual void update(double dt) = 0;

  virtual void draw(render::Canvas2D &canvas) const = 0;

  void setProcessMode(ProcessMode mode) { this->processMode = mode; }

  ProcessMode getProcessMode() const { return this->processMode; }

protected:
  SceneLayer() = default;
};

} // namespace celeste::scene
