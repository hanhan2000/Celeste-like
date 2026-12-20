#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class PlayerFootstepEvent : public event::Event {
private:
  math::Vec2 foot;
  float halfWidth = 0.0f;

public:
  PlayerFootstepEvent(const math::Vec2 &foot, float halfWidth)
      : foot(foot), halfWidth(halfWidth) {}

  const math::Vec2 &getFoot() const { return this->foot; }
  float getHalfWidth() const { return this->halfWidth; }
};

} // namespace celeste::game
