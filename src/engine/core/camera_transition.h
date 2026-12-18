#pragma once

#include "engine/animation/tween.h"
#include "engine/physics/vec.h"

class CameraTransition {
private:
  Tween<Vec2> tween;
  Vec2 targetPosition;

public:
  void start(const Vec2 &start, const Vec2 &target, float duration);

  void stop();

  void update(float dt);

  bool isActive() const;

  Vec2 getPosition() const;
};
