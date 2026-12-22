#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class Player;

class PlayerTransitionListener {
private:
  Player &player;
  std::vector<event::EventManager::Subscription> subscriptions;

public:
  explicit PlayerTransitionListener(Player &player);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
