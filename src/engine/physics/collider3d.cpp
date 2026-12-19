#include "engine/physics/collider3d.h"

Collider3D::Collider3D(Shape3DPtr shape) : shape(std::move(shape)) {}

Transform3D Collider3D::getWorldTransform(
    const Transform3D &bodyTransform) const {
  const Quat bodyRotation = bodyTransform.getRotation();
  Transform3D result;
  result.setPosition(bodyTransform.getPosition() +
                     bodyRotation.rotate(this->offset));
  result.setRotation(bodyRotation * this->rotation);
  return result;
}
