#pragma once

#include "engine/physics/shape2d.h"

#include <functional>
#include <map>
#include <optional>
#include <typeindex>
#include <utility>

struct Manifold2D {
  Vec2 normal;
  Vec2 point;
  float penetration = 0.0f;
};

class CollisionDispatcher2D {
public:
  using CollideFn = std::optional<Manifold2D>(*)(
      const Shape2D &, const Transform2D &,
      const Shape2D &, const Transform2D &);

private:
  using Handler = std::function<std::optional<Manifold2D>(
      const Shape2D &, const Transform2D &,
      const Shape2D &, const Transform2D &)>;

  std::map<std::pair<std::type_index, std::type_index>, Handler> handlers;

public:
  void registerPair(std::type_index a, std::type_index b, CollideFn fn);

  std::optional<Manifold2D> collide(const Shape2D &a, const Transform2D &ta,
                                    const Shape2D &b,
                                    const Transform2D &tb) const;
};

std::optional<Manifold2D> collideConvex2D(const Shape2D &a,
                                          const Transform2D &ta,
                                          const Shape2D &b,
                                          const Transform2D &tb);

bool overlap2D(const Shape2D &a, const Transform2D &ta, const Shape2D &b,
               const Transform2D &tb);

bool sweepShape2D(const Shape2D &a, const Transform2D &ta,
                  const Vec2 &motion, const Shape2D &b, const Transform2D &tb,
                  const CollisionDispatcher2D &dispatcher, float &time,
                  Vec2 &normal, Vec2 &point);

bool pointInShape2D(const Shape2D &shape, const Transform2D &transform,
                    const Vec2 &point);

bool raycastShape2D(const Shape2D &shape, const Transform2D &transform,
                    const Vec2 &origin, const Vec2 &direction,
                    float maxDistance, float &distance, Vec2 &normal,
                    Vec2 &point);
