#pragma once

#include "engine/math/vec.h"

namespace celeste::physics {
class Body2D;
}

namespace celeste::game {

// 可携带静态随动实体（例如尖刺）的平台，对应原版 Platform 对 StaticMover 的支持。
class Platform {
public:
  virtual ~Platform() = default;

  // 平台碰撞体，静态随动实体据此判断贴合、跟随位置与启停状态。
  virtual const physics::Body2D *getSolidBody() const = 0;

  // 仅影响渲染的抖动偏移，不改变逻辑位置。
  virtual math::Vec2 getShakeOffset() const { return {}; }
};

} // namespace celeste::game
