#pragma once

#include "engine/physics/shape3d.h"

#include <optional>

namespace celeste::physics {

struct Manifold3D {
  math::Vec3 normal;
  math::Vec3 point;
  float penetration = 0.0f;
};

std::optional<Manifold3D> collideConvex3D(const Shape3D &a,
                                          const core::Transform3D &ta,
                                          const Shape3D &b,
                                          const core::Transform3D &tb);

bool overlap3D(const Shape3D &a, const core::Transform3D &ta, const Shape3D &b,
               const core::Transform3D &tb);

bool sweepShape3D(const Shape3D &a, const core::Transform3D &ta, const math::Vec3 &motion,
                  const Shape3D &b, const core::Transform3D &tb, float &time,
                  math::Vec3 &normal, math::Vec3 &point);

} // namespace celeste::physics
