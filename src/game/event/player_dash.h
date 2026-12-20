#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class PlayerDashEvent : public event::Event {
private:
  math::Vec2 direction;
  bool dashB = false;

public:
  PlayerDashEvent(const math::Vec2 &direction, bool dashB)
      : direction(direction), dashB(dashB) {}

  const math::Vec2 &getDirection() const { return this->direction; }
  bool isDashB() const { return this->dashB; }
};

} // namespace celeste::game
