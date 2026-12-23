#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class PlayerDeadEvent;
class PlayerRespawnEvent;
class StrawberryPulse;
class StrawberryPulseEvent;

class StrawberryPulseListener {
private:
  StrawberryPulse &effect;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onStrawberryPulse(const StrawberryPulseEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);
  void onPlayerRespawn(const PlayerRespawnEvent &event);

public:
  explicit StrawberryPulseListener(StrawberryPulse &effect);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
