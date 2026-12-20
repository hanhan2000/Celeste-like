#pragma once

#include "engine/math/vec.h"

#include <algorithm>
#include <cstdint>

namespace celeste::physics {

enum class BodyMode {
  Static,
  Dynamic,
  Kinematic,
};

struct CollisionFilter {
  uint32_t layer = 1u;
  uint32_t mask = 0xFFFFFFFFu;

  bool collidesWith(const CollisionFilter &other) const {
    return (this->layer & other.mask) != 0u && (other.layer & this->mask) != 0u;
  }
};

struct PhysicsMaterial {
  float friction = 0.5f;
  float restitution = 0.0f;
};

struct AABB2D {
  math::Vec2 min;
  math::Vec2 max;

  bool overlaps(const AABB2D &other) const {
    return this->min.getX() < other.max.getX() &&
           this->max.getX() > other.min.getX() &&
           this->min.getY() < other.max.getY() &&
           this->max.getY() > other.min.getY();
  }

  void expand(const math::Vec2 &point) {
    this->min.setX(std::min(this->min.getX(), point.getX()));
    this->min.setY(std::min(this->min.getY(), point.getY()));
    this->max.setX(std::max(this->max.getX(), point.getX()));
    this->max.setY(std::max(this->max.getY(), point.getY()));
  }

  void expand(const AABB2D &other) {
    this->min.setX(std::min(this->min.getX(), other.min.getX()));
    this->min.setY(std::min(this->min.getY(), other.min.getY()));
    this->max.setX(std::max(this->max.getX(), other.max.getX()));
    this->max.setY(std::max(this->max.getY(), other.max.getY()));
  }
};

struct AABB3D {
  math::Vec3 min;
  math::Vec3 max;

  bool overlaps(const AABB3D &other) const {
    return this->min.x<other.max.x &&this->max.x> other.min.x &&
           this->min.y<other.max.y &&this->max.y> other.min.y &&
           this->min.z<other.max.z &&this->max.z> other.min.z;
  }

  void expand(const math::Vec3 &point) {
    this->min.x = std::min(this->min.x, point.x);
    this->min.y = std::min(this->min.y, point.y);
    this->min.z = std::min(this->min.z, point.z);
    this->max.x = std::max(this->max.x, point.x);
    this->max.y = std::max(this->max.y, point.y);
    this->max.z = std::max(this->max.z, point.z);
  }

  void expand(const AABB3D &other) {
    this->min.x = std::min(this->min.x, other.min.x);
    this->min.y = std::min(this->min.y, other.min.y);
    this->min.z = std::min(this->min.z, other.min.z);
    this->max.x = std::max(this->max.x, other.max.x);
    this->max.y = std::max(this->max.y, other.max.y);
    this->max.z = std::max(this->max.z, other.max.z);
  }
};

} // namespace celeste::physics
