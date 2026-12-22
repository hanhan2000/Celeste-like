#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class NPC00Granny;
class Player;

class GrannyTalkRequestedEvent final : public event::Event {
private:
  Player &player;
  NPC00Granny &granny;

public:
  GrannyTalkRequestedEvent(Player &player, NPC00Granny &granny)
      : player(player), granny(granny) {}

  Player &getPlayer() const { return this->player; }

  NPC00Granny &getGranny() const { return this->granny; }
};

} // namespace celeste::game
