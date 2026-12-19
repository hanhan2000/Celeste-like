#pragma once

#include "engine/physics/shape3d.h"

#include <functional>
#include <map>
#include <optional>
#include <typeindex>
#include <utility>

struct Manifold3D {
  Vec3 normal;
  Vec3 point;
  float penetration = 0.0f;
};

class CollisionDispatcher3D {
public:
  using CollideFn = std::optional<Manifold3D>(*)(
      const Shape3D &, const Transform3D &,
      const Shape3D &, const Transform3D &);

private:
  using Handler = std::function<std::optional<Manifold3D>(
      const Shape3D &, const Transform3D &,
      const Shape3D &, const Transform3D &)>;

  std::map<std::pair<std::type_index, std::type_index>, Handler> handlers;

public:
  void registerPair(std::type_index a, std::type_index b, CollideFn fn);

  std::optional<Manifold3D> collide(const Shape3D &a, const Transform3D &ta,
                                    const Shape3D &b,
                                    const Transform3D &tb) const;
};

std::optional<Manifold3D> collideConvex3D(const Shape3D &a,
                                          const Transform3D &ta,
                                          const Shape3D &b,
                                          const Transform3D &tb);

bool overlap3D(const Shape3D &a, const Transform3D &ta, const Shape3D &b,
               const Transform3D &tb);

bool sweepShape3D(const Shape3D &a, const Transform3D &ta,
                  const Vec3 &motion, const Shape3D &b, const Transform3D &tb,
                  const CollisionDispatcher3D &dispatcher, float &time,
                  Vec3 &normal, Vec3 &point);

bool pointInShape3D(const Shape3D &shape, const Transform3D &transform,
                    const Vec3 &point);

bool raycastShape3D(const Shape3D &shape, const Transform3D &transform,
                    const Vec3 &origin, const Vec3 &direction,
                    float maxDistance, float &distance, Vec3 &normal,
                    Vec3 &point);
