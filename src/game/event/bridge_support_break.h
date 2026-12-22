#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class Bridge;

class BridgeSupportBreakEvent final : public event::Event {
private:
  const Bridge *source = nullptr;
  math::Vec2 position;

public:
  BridgeSupportBreakEvent(const Bridge &source, const math::Vec2 &position)
      : source(&source), position(position) {}

  const Bridge *getSource() const { return this->source; }

  const math::Vec2 &getPosition() const { return this->position; }
};

} // namespace celeste::game
