#pragma once

#include "engine/entity/state.h"
#include "game/entity/player/player.h"

#include <memory>

namespace celeste::game {

class PlayerNormalState : public entity::EntityState<Player> {
private:
  float maxFall = 0.0f;

public:
  void enter(Player &player) override;

  std::unique_ptr<entity::EntityState<Player>> update(Player &player,
                                              float dt) override;
};

class PlayerClimbState : public entity::EntityState<Player> {
private:
  float noMoveTimer = 0.0f;

  bool slipCheck(Player &player) const;

  void hop(Player &player);

public:
  void enter(Player &player) override;

  std::unique_ptr<entity::EntityState<Player>> update(Player &player,
                                              float dt) override;

  void exit(Player &player) override;
};

class PlayerDashState : public entity::EntityState<Player> {
private:
  static constexpr float DASH_PARTICLE_INTERVAL = .02f;

  math::Vec2 direction;

  float timeLeft = 0.0f;
  float particleTimer = 0.0f;
  bool resolved = false;
  bool dashB = false;

  static math::Vec2 resolveDirection(Player &player);

  void finish(Player &player);

public:
  void enter(Player &player) override;

  std::unique_ptr<entity::EntityState<Player>> update(Player &player,
                                              float dt) override;

  void exit(Player &player) override;
};

class PlayerFrozenState : public entity::EntityState<Player> {
public:
  void enter(Player &player) override;

  std::unique_ptr<entity::EntityState<Player>> update(Player &player,
                                                      float dt) override;

  void exit(Player &player) override;
};

} // namespace celeste::game
