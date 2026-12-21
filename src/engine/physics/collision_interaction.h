#pragma once

#include "engine/physics/physics_defs.h"

namespace celeste::physics {

class Body2D;
class Collider2D;

struct CollisionInteractionContext2D {
  const Body2D *selfBody = nullptr;
  const Collider2D *selfCollider = nullptr;

  const Body2D *otherBody = nullptr;
  const Collider2D *otherCollider = nullptr;

  AABB2D selfBounds;
  AABB2D otherBounds;

  math::Vec2 motion;
  math::Vec2 normal;
  math::Vec2 point;
  float penetration = 0.0f;
  float time = 1.0f;

  bool isSource = false;
  bool sensor = false;
};

class CollisionInteraction2D {
public:
  virtual ~CollisionInteraction2D() = default;

  virtual bool allowSweep(const CollisionInteractionContext2D &) const {
    return true;
  }

  virtual bool allowOverlap(const CollisionInteractionContext2D &) const {
    return true;
  }

  virtual bool allowRaycast(const CollisionInteractionContext2D &) const {
    return true;
  }

  virtual bool allowPoint(const CollisionInteractionContext2D &) const {
    return true;
  }

  virtual bool allowContact(const CollisionInteractionContext2D &) const {
    return true;
  }
};

} // namespace celeste::physics
