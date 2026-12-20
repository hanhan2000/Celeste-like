#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class PlayerDashParticleEvent : public event::Event {
private:
  math::Vec2 center;
  math::Vec2 direction;
  bool dashB = false;

public:
  PlayerDashParticleEvent(const math::Vec2 &center, const math::Vec2 &direction,
                          bool dashB)
      : center(center), direction(direction), dashB(dashB) {}

  const math::Vec2 &getCenter() const { return this->center; }
  const math::Vec2 &getDirection() const { return this->direction; }
  bool isDashB() const { return this->dashB; }
};

} // namespace celeste::game
