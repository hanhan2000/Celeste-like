#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class Player;
class PlayerDashEvent;
class PlayerDashScreen;
class PlayerDeadEvent;
class PlayerRespawnEvent;

// dash 的屏幕表现监听：把事件转成 PlayerDashScreen 的触发调用。
class PlayerDashScreenListener {
private:
  Player &player;
  PlayerDashScreen &effect;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);
  void onPlayerRespawn(const PlayerRespawnEvent &event);

public:
  PlayerDashScreenListener(Player &player, PlayerDashScreen &effect);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
