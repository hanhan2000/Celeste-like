#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class Player;

class PlayerRespawnEvent final : public event::Event {
private:
  Player &player;

public:
  explicit PlayerRespawnEvent(Player &player) : player(player) {}

  Player &getPlayer() const { return this->player; }
};

} // namespace celeste::game
