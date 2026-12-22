#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class StrawberryWingsBurstEvent : public event::Event {
private:
  math::Vec2 position;

public:
  explicit StrawberryWingsBurstEvent(const math::Vec2 &position)
      : position(position) {}

  const math::Vec2 &getPosition() const { return this->position; }
};

} // namespace celeste::game
