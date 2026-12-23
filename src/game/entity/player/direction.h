#pragma once

namespace celeste::game {

// 暂时定义到 player 包中，之后会迁移到 engine
enum Direction {
  UP,
  DOWN,
  LEFT,
  RIGHT,
  UP_RIGHT,
  UP_LEFT,
  DOWN_RIGHT,
  DOWN_LEFT,
  NONE,
};

} // namespace celeste::game
