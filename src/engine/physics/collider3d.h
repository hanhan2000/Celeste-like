#pragma once

#include "engine/core/transform.h"
#include "engine/physics/shape3d.h"

namespace celeste::physics {

class Body3D;

class Collider3D {
  friend class PhysicsWorld3D;
  friend class Body3D;

private:
  Body3D *owner = nullptr;
  Shape3DPtr shape;
  math::Vec3 offset;
  math::Quat rotation;
  PhysicsMaterial material;
  bool sensor = false;

  void notifyChanged();

public:
  Collider3D() = default;
  explicit Collider3D(Shape3DPtr shape);

  const Shape3DPtr &getShape() const { return this->shape; }
  void setShape(Shape3DPtr shape);

  const math::Vec3 &getOffset() const { return this->offset; }
  void setOffset(const math::Vec3 &offset);

  const math::Quat &getRotation() const { return this->rotation; }
  void setRotation(const math::Quat &rotation);

  const PhysicsMaterial &getMaterial() const { return this->material; }
  PhysicsMaterial &getMaterial() { return this->material; }

  bool isSensor() const { return this->sensor; }
  void setSensor(bool sensor) { this->sensor = sensor; }

  core::Transform3D getWorldTransform(const core::Transform3D &bodyTransform) const;
};

} // namespace celeste::physics
