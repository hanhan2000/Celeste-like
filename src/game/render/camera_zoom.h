#pragma once

#include "engine/math/vec.h"
#include "engine/service/service.h"

namespace celeste::game {

// 原版 Level.Zoom / ZoomFocusPoint 的对应实现
class CameraZoom : public service::Service {
private:
  float zoom = 1.0f;
  float fromZoom = 1.0f;
  float toZoom = 1.0f;
  float targetZoom = 1.0f;

  math::Vec2 focus{160.0f, 90.0f};
  math::Vec2 fromFocus{160.0f, 90.0f};
  math::Vec2 targetFocus{160.0f, 90.0f};

  float elapsed = 0.0f;
  float duration = 0.0f;
  bool active = false;
  bool across = false;
  bool resetAtEnd = false;

public:
  void zoomTo(const math::Vec2 &focus, float zoom, float duration);

  void zoomAcross(const math::Vec2 &focus, float zoom, float duration);

  void zoomBack(float duration);

  void reset();

  void update(float delta);

  bool isAnimating() const { return this->active; }

  float getZoom() const { return this->zoom; }

  float getTargetZoom() const { return this->targetZoom; }

  const math::Vec2 &getFocus() const { return this->focus; }
};

} // namespace celeste::game
