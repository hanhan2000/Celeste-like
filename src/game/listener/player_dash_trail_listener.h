#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class PlayerDashEvent;
class PlayerDashTrail;
class PlayerDeadEvent;

class PlayerDashTrailListener {
private:
  PlayerDashTrail &effect;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);

public:
  explicit PlayerDashTrailListener(PlayerDashTrail &effect);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
