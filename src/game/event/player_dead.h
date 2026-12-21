#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class Player;
class Level;

class PlayerDeadEvent final : public event::Event {
private:
  Player &player;

  Level &level;

  math::Vec2 center;

public:
  PlayerDeadEvent(Player &player, Level &level, const math::Vec2 &center)
      : player(player), level(level), center(center) {}

  Player &getPlayer() const { return this->player; }

  Level &getLevel() const { return this->level; }

  const math::Vec2 &getCenter() const { return this->center; }
};

} // namespace celeste::game
