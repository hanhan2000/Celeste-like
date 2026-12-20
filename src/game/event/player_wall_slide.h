#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class PlayerWallSlideEvent : public event::Event {
private:
  math::Vec2 center;

  int wallDir = 0;

public:
  PlayerWallSlideEvent(const math::Vec2 &center, int wallDir)
      : center(center), wallDir(wallDir) {}

  const math::Vec2 &getCenter() const { return this->center; }

  int getWallDir() const { return this->wallDir; }
};

} // namespace celeste::game
