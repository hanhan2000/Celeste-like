#pragma once

#include "engine/core/transform.h"
#include "engine/physics/shape2d.h"

class Collider2D {
  friend class PhysicsWorld2D;

private:
  Shape2DPtr shape;
  Vec2 offset;
  float rotation = 0.0f;
  PhysicsMaterial material;
  bool sensor = false;

public:
  Collider2D() = default;
  explicit Collider2D(Shape2DPtr shape);

  const Shape2DPtr &getShape() const { return this->shape; }
  Shape2DPtr &getShape() { return this->shape; }
  void setShape(Shape2DPtr shape) { this->shape = std::move(shape); }

  const Vec2 &getOffset() const { return this->offset; }
  void setOffset(const Vec2 &offset) { this->offset = offset; }

  float getRotation() const { return this->rotation; }
  void setRotation(float rotation) { this->rotation = rotation; }

  const PhysicsMaterial &getMaterial() const { return this->material; }
  PhysicsMaterial &getMaterial() { return this->material; }

  bool isSensor() const { return this->sensor; }
  void setSensor(bool sensor) { this->sensor = sensor; }

  Transform2D getWorldTransform(const Transform2D &bodyTransform) const;
};
