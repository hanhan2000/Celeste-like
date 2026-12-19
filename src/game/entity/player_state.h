#pragma once

#include "engine/entity/state.h"
#include "game/entity/player.h"

#include <memory>

class PlayerNormalState : public EntityState<Player> {
public:
  void enter(Player &player) override;

  std::unique_ptr<EntityState<Player>> update(Player &player,
                                              float dt) override;
};

class PlayerClimbState : public EntityState<Player> {
private:
  float noMoveTimer = 0.0f;
  int lastClimbMove = 0;

  bool slipCheck(Player &player) const;

  void hop(Player &player);

public:
  void enter(Player &player) override;

  std::unique_ptr<EntityState<Player>> update(Player &player,
                                              float dt) override;

  void exit(Player &player) override;
};

class PlayerDashState : public EntityState<Player> {
private:
  static constexpr float DASH_PARTICLE_INTERVAL = .02f;

  Vec2 direction;

  float timeLeft = 0.0f;
  float particleTimer = 0.0f;
  bool resolved = false;
  bool dashB = false;

  static Vec2 resolveDirection(Player &player);

  void finish(Player &player);

public:
  void enter(Player &player) override;

  std::unique_ptr<EntityState<Player>> update(Player &player,
                                              float dt) override;

  void exit(Player &player) override;
};
