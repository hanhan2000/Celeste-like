#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

enum class PlayerClimbType {
  Grab,
  Handhold,
  LetGo,
  ClimbLedge,
};

class PlayerClimbEvent : public event::Event {
private:
  PlayerClimbType type;
  math::Vec2 wallPoint;

public:
  PlayerClimbEvent(PlayerClimbType type, const math::Vec2 &wallPoint)
      : type(type), wallPoint(wallPoint) {}

  PlayerClimbType getType() const { return this->type; }

  const math::Vec2 &getWallPoint() const { return this->wallPoint; }
};

} // namespace celeste::game
