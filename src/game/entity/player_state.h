#pragma once

#include "engine/entity/state.h"
#include "game/entity/player.h"

#include <memory>

class PlayerNormalState : public EntityState<Player> {
private:
  float varJumpTimer = 0.0f;
  float jumpGraceTimer = 0.0f;
  float jumpBufferTimer = 0.0f;

public:
  std::unique_ptr<EntityState<Player>> update(Player &player,
                                              float dt) override;
};
