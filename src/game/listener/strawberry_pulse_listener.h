#pragma once

#include "engine/event/event_manager.h"
#include "game/effect/displacement_bursts.h"

#include <vector>

namespace celeste::game {

class PlayerDeadEvent;
class PlayerRespawnEvent;
class StrawberryPulseEvent;

class StrawberryPulseListener {
private:
  DisplacementBursts bursts;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onStrawberryPulse(const StrawberryPulseEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);
  void onPlayerRespawn(const PlayerRespawnEvent &event);

public:
  void subscribe(event::EventManager &events);

  void update(float dt);

  void appendBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
