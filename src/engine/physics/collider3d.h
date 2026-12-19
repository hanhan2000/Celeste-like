#pragma once

#include "engine/core/transform.h"
#include "engine/physics/shape3d.h"

class Collider3D {
  friend class PhysicsWorld3D;

private:
  Shape3DPtr shape;
  Vec3 offset;
  Quat rotation;
  PhysicsMaterial material;
  bool sensor = false;

public:
  Collider3D() = default;
  explicit Collider3D(Shape3DPtr shape);

  const Shape3DPtr &getShape() const { return this->shape; }
  Shape3DPtr &getShape() { return this->shape; }
  void setShape(Shape3DPtr shape) { this->shape = std::move(shape); }

  const Vec3 &getOffset() const { return this->offset; }
  void setOffset(const Vec3 &offset) { this->offset = offset; }

  const Quat &getRotation() const { return this->rotation; }
  void setRotation(const Quat &rotation) { this->rotation = rotation; }

  const PhysicsMaterial &getMaterial() const { return this->material; }
  PhysicsMaterial &getMaterial() { return this->material; }

  bool isSensor() const { return this->sensor; }
  void setSensor(bool sensor) { this->sensor = sensor; }

  Transform3D getWorldTransform(const Transform3D &bodyTransform) const;
};
