#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class SnowWallLandEvent : public event::Event {
private:
  math::Vec2 position;
  math::Vec2 size;

public:
  SnowWallLandEvent(const math::Vec2 &position, const math::Vec2 &size)
      : position(position), size(size) {}

  const math::Vec2 &getPosition() const { return this->position; }
  const math::Vec2 &getSize() const { return this->size; }
};

} // namespace celeste::game
