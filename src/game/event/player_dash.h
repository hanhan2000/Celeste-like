#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

class PlayerDashEvent : public Event {
private:
  Vec2 direction;
  bool dashB = false;

public:
  PlayerDashEvent(const Vec2 &direction, bool dashB)
      : direction(direction), dashB(dashB) {}

  const Vec2 &getDirection() const { return this->direction; }
  bool isDashB() const { return this->dashB; }
};
