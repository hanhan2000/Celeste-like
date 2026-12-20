#pragma once

#include "engine/physics/shape2d.h"

#include <optional>

namespace celeste::physics {

struct Manifold2D {
  math::Vec2 normal;
  math::Vec2 point;
  float penetration = 0.0f;
};

std::optional<Manifold2D> collideConvex2D(const Shape2D &a,
                                          const core::Transform2D &ta,
                                          const Shape2D &b,
                                          const core::Transform2D &tb);

bool overlap2D(const Shape2D &a, const core::Transform2D &ta, const Shape2D &b,
               const core::Transform2D &tb);

bool sweepShape2D(const Shape2D &a, const core::Transform2D &ta, const math::Vec2 &motion,
                  const Shape2D &b, const core::Transform2D &tb, float &time,
                  math::Vec2 &normal, math::Vec2 &point);

} // namespace celeste::physics
