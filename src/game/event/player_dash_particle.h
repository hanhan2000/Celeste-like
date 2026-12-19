#pragma once

#include "engine/event/event.h"
#include "engine/physics/vec.h"

class PlayerDashParticleEvent : public Event {
private:
  Vec2 center;
  Vec2 direction;
  bool dashB = false;

public:
  PlayerDashParticleEvent(const Vec2 &center, const Vec2 &direction,
                          bool dashB)
      : center(center), direction(direction), dashB(dashB) {}

  const Vec2 &getCenter() const { return this->center; }
  const Vec2 &getDirection() const { return this->direction; }
  bool isDashB() const { return this->dashB; }
};
