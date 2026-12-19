#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

class PlayerFootstepEvent : public Event {
private:
  Vec2 foot;
  float halfWidth = 0.0f;

public:
  PlayerFootstepEvent(const Vec2 &foot, float halfWidth)
      : foot(foot), halfWidth(halfWidth) {}

  const Vec2 &getFoot() const { return this->foot; }
  float getHalfWidth() const { return this->halfWidth; }
};
