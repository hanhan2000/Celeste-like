#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class Player;

class PlayerDeadEvent final : public event::Event {
private:
  Player &player;

  math::Vec2 center;

public:
  PlayerDeadEvent(Player &player, const math::Vec2 &center)
      : player(player), center(center) {}

  Player &getPlayer() const { return this->player; }

  const math::Vec2 &getCenter() const { return this->center; }
};

} // namespace celeste::game
