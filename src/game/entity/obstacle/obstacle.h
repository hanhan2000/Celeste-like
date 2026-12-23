#pragma once

#include "engine/entity/physics_entity.h"

namespace celeste::game {

class Player;

class Obstacle : public entity::PhysicsEntity2D {
public:
  // Room 在固定帧更新前调用；无需接触行为的障碍使用默认实现。
  virtual void checkTrigger(Player &) {}

  // Room 在渲染插值前调用；只有需要推进渲染状态的障碍才覆盖。
  virtual void present(float) {}
};

} // namespace celeste::game
