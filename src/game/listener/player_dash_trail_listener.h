#pragma once

#include "engine/event/event_manager.h"
#include "game/effect/player_dash_trail.h"

#include <vector>

namespace celeste::render {
class CanvasSpace;
}

namespace celeste::game {

class Player;
class PlayerDashEvent;
class PlayerDeadEvent;

class PlayerDashTrailListener {
private:
  static constexpr float SECOND_DELAY = .08f;

  Player &player;
  PlayerDashTrail effect;

  std::vector<event::EventManager::Subscription> subscriptions;

  bool pendingFirst = false;
  bool pendingSecond = false;
  bool dashB = false;
  float secondDelay = 0.0f;

  void capture();
  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);

public:
  PlayerDashTrailListener(Player &player, render::CanvasSpace &space,
                          int order);

  void subscribe(event::EventManager &events);
  void update(float dt);
};

} // namespace celeste::game
