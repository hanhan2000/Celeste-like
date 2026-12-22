#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class StrawberryPulseEvent : public event::Event {
private:
  math::Vec2 position;
  float alpha = 0.0f;

public:
  StrawberryPulseEvent(const math::Vec2 &position, float alpha)
      : position(position), alpha(alpha) {}

  const math::Vec2 &getPosition() const { return this->position; }
  float getAlpha() const { return this->alpha; }
};

} // namespace celeste::game
