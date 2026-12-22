#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class BirdNPC;
class Player;

class BirdEndingRequestedEvent final : public event::Event {
private:
  Player &player;
  BirdNPC &bird;

public:
  BirdEndingRequestedEvent(Player &player, BirdNPC &bird)
      : player(player), bird(bird) {}

  Player &getPlayer() const { return this->player; }

  BirdNPC &getBird() const { return this->bird; }
};

} // namespace celeste::game
