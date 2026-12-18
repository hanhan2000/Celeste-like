#pragma once

#include "engine/entity/state.h"
#include "game/entity/player.h"

#include <memory>

class PlayerNormalState : public EntityState<Player> {
private:
  // 与 Physics2D 的最大下落速度保持一致
  static constexpr float MAX_FALL_SPEED = 160.0f;

  bool fastJump = false;

  float varJumpTimer = 0.0f;
  float jumpGraceTimer = 0.0f;
  float jumpBufferTimer = 0.0f;

public:
  std::unique_ptr<EntityState<Player>> update(Player &player,
                                              float dt) override;
};
