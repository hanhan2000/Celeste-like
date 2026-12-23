#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class PlayerDeathEffect;

class PlayerDeathEffectListener {
private:
  PlayerDeathEffect &effect;
  std::vector<event::EventManager::Subscription> subscriptions;

public:
  explicit PlayerDeathEffectListener(PlayerDeathEffect &effect);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
