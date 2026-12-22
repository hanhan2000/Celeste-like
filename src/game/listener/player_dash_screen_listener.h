#pragma once

#include "engine/event/event_manager.h"
#include "game/effect/player_dash_wave.h"

#include <vector>

namespace celeste::render {
class CameraShake;
}

namespace celeste::game {

class Player;
class PlayerDashEvent;
class PlayerDeadEvent;
class PlayerRespawnEvent;

// dash 的屏幕表现：触发引擎相机抖动，并推进游戏侧圆形波动状态。
class PlayerDashScreenListener {
private:
  Player &player;
  render::CameraShake &shake;
  PlayerDashWave wave;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDead(const PlayerDeadEvent &event);
  void onPlayerRespawn(const PlayerRespawnEvent &event);

public:
  PlayerDashScreenListener(Player &player, render::CameraShake &shake);

  void subscribe(event::EventManager &events);
  void update(float dt);

  void fillBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
