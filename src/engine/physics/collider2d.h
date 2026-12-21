#pragma once

#include "engine/core/transform.h"
#include "engine/physics/shape2d.h"

#include <vector>

namespace celeste::physics {

class Body2D;
class CollisionInteraction2D;

class Collider2D {
  friend class PhysicsWorld2D;
  friend class Body2D;

private:
  Body2D *owner = nullptr;
  Shape2DPtr shape;
  math::Vec2 offset;
  float rotation = 0.0f;
  PhysicsMaterial material;
  bool sensor = false;
  std::vector<CollisionInteraction2D *> interactions;

  void notifyChanged();

public:
  Collider2D() = default;
  explicit Collider2D(Shape2DPtr shape);

  const Shape2DPtr &getShape() const { return this->shape; }
  void setShape(Shape2DPtr shape);

  const math::Vec2 &getOffset() const { return this->offset; }
  void setOffset(const math::Vec2 &offset);

  float getRotation() const { return this->rotation; }
  void setRotation(float rotation);

  const PhysicsMaterial &getMaterial() const { return this->material; }
  PhysicsMaterial &getMaterial() { return this->material; }

  bool isSensor() const { return this->sensor; }
  void setSensor(bool sensor) { this->sensor = sensor; }

  void addInteraction(CollisionInteraction2D &interaction);
  void removeInteraction(CollisionInteraction2D &interaction);
  const std::vector<CollisionInteraction2D *> &getInteractions() const {
    return this->interactions;
  }

  core::Transform2D
  getWorldTransform(const core::Transform2D &bodyTransform) const;
};

} // namespace celeste::physics
