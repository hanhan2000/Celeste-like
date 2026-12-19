#pragma once

#include "engine/event/event.h"
#include "engine/physics/vec.h"

class PlayerWallSlideEvent : public Event {
private:
  Vec2 center;

  int wallDir = 0;

public:
  PlayerWallSlideEvent(const Vec2 &center, int wallDir)
      : center(center), wallDir(wallDir) {}

  const Vec2 &getCenter() const { return this->center; }

  int getWallDir() const { return this->wallDir; }
};
