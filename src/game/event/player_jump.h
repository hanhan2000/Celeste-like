#pragma once

#include "engine/event/event.h"

// 左右表示墙所在的一侧，不是起跳方向。

namespace celeste::game {

enum class PlayerJumpType {
  Normal,
  WallLeft,
  WallRight,
  ClimbLeft,
  ClimbRight,
};

class PlayerJumpEvent : public event::Event {
private:
  PlayerJumpType type;

public:
  explicit PlayerJumpEvent(PlayerJumpType type) : type(type) {}

  PlayerJumpType getType() const { return this->type; }
};

} // namespace celeste::game
