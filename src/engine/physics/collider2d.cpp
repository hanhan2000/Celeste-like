#include "engine/physics/collider2d.h"

#include "engine/physics/body2d.h"

#include <algorithm>

namespace celeste::physics {

using namespace celeste::core;
using namespace celeste::math;

Collider2D::Collider2D(Shape2DPtr shape) : shape(std::move(shape)) {}

void Collider2D::notifyChanged() {
  if (this->owner != nullptr)
    this->owner->markDirty();
}

void Collider2D::setShape(Shape2DPtr shape) {
  this->shape = std::move(shape);
  this->notifyChanged();
}

void Collider2D::setOffset(const Vec2 &offset) {
  this->offset = offset;
  this->notifyChanged();
}

void Collider2D::setRotation(float rotation) {
  this->rotation = rotation;
  this->notifyChanged();
}

void Collider2D::addInteraction(CollisionInteraction2D &interaction) {
  if (std::find(this->interactions.begin(), this->interactions.end(),
                &interaction) == this->interactions.end())
    this->interactions.push_back(&interaction);
}

void Collider2D::removeInteraction(CollisionInteraction2D &interaction) {
  this->interactions.erase(std::remove(this->interactions.begin(),
                                       this->interactions.end(), &interaction),
                           this->interactions.end());
}

Transform2D
Collider2D::getWorldTransform(const Transform2D &bodyTransform) const {
  Transform2D local;
  local.setPosition(this->offset);
  local.setRotation(this->rotation);
  return bodyTransform * local;
}

} // namespace celeste::physics
