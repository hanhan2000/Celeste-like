#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class SnowWall;

class SnowWallShakeEvent : public event::Event {
private:
  const SnowWall *source = nullptr;
  math::Vec2 position;
  math::Vec2 size;

public:
  SnowWallShakeEvent(const SnowWall &source, const math::Vec2 &position,
                     const math::Vec2 &size)
      : source(&source), position(position), size(size) {}

  const SnowWall *getSource() const { return this->source; }
  const math::Vec2 &getPosition() const { return this->position; }
  const math::Vec2 &getSize() const { return this->size; }
};

} // namespace celeste::game
