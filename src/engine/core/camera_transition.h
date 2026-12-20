#pragma once

#include "engine/core/tween.h"
#include "engine/math/vec.h"

namespace celeste::core {

class CameraTransition {
private:
  Tween<math::Vec2> tween;
  math::Vec2 targetPosition;

public:
  void start(const math::Vec2 &start, const math::Vec2 &target, float duration);

  void stop();

  void update(float dt);

  bool isActive() const;

  math::Vec2 getPosition() const;
};

} // namespace celeste::core
