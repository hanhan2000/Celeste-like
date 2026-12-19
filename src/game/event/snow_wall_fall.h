#pragma once

#include "engine/event/event.h"
#include "engine/physics/vec.h"

class SnowWallFallEvent : public Event {
private:
  Vec2 position;
  Vec2 size;

public:
  SnowWallFallEvent(const Vec2 &position, const Vec2 &size)
      : position(position), size(size) {}

  const Vec2 &getPosition() const { return this->position; }
  const Vec2 &getSize() const { return this->size; }
};
