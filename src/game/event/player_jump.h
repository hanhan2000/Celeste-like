#pragma once

#include "engine/event/event.h"

// 左右表示墙所在的一侧，不是起跳方向。
enum class PlayerJumpType {
  Normal,
  WallLeft,
  WallRight,
  ClimbLeft,
  ClimbRight,
};

class PlayerJumpEvent : public Event {
private:
  PlayerJumpType type;

public:
  explicit PlayerJumpEvent(PlayerJumpType type) : type(type) {}

  PlayerJumpType getType() const { return this->type; }
};
