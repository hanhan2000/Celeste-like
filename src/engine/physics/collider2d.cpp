#include "engine/physics/collider2d.h"

Collider2D::Collider2D(Shape2DPtr shape) : shape(std::move(shape)) {}

Transform2D Collider2D::getWorldTransform(
    const Transform2D &bodyTransform) const {
  Transform2D local;
  local.setPosition(this->offset);
  local.setRotation(this->rotation);
  return bodyTransform * local;
}
