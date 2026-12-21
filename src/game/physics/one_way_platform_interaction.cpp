#include "game/physics/one_way_platform_interaction.h"

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;

namespace {

float minimumAlong(const AABB2D &bounds, const Vec2 &direction) {
  const float x =
      direction.getX() >= 0.0f ? bounds.min.getX() : bounds.max.getX();
  const float y =
      direction.getY() >= 0.0f ? bounds.min.getY() : bounds.max.getY();
  return direction.getX() * x + direction.getY() * y;
}

float maximumAlong(const AABB2D &bounds, const Vec2 &direction) {
  const float x =
      direction.getX() >= 0.0f ? bounds.max.getX() : bounds.min.getX();
  const float y =
      direction.getY() >= 0.0f ? bounds.max.getY() : bounds.min.getY();
  return direction.getX() * x + direction.getY() * y;
}

bool isAligned(const Vec2 &a, const Vec2 &b) {
  return Vec2::dot(a, b) > 0.5f;
}

} // namespace

OneWayPlatformInteraction2D::OneWayPlatformInteraction2D(
    const Vec2 &normal, float margin)
    : margin(margin) {
  this->setNormal(normal);
}

void OneWayPlatformInteraction2D::setNormal(const Vec2 &normal) {
  const float length = normal.length();
  if (length <= 0.000001f)
    return;

  this->normal = normal * (1.0f / length);
}

void OneWayPlatformInteraction2D::setMargin(float margin) {
  this->margin = margin;
}

bool OneWayPlatformInteraction2D::allowSweep(
    const CollisionInteractionContext2D &context) const {
  if (context.isSource)
    return true;

  if (Vec2::dot(context.motion, this->normal) >= 0.0f)
    return false;

  if (!isAligned(context.normal, this->normal))
    return false;

  return minimumAlong(context.otherBounds, this->normal) >=
         maximumAlong(context.selfBounds, this->normal) - this->margin;
}

bool OneWayPlatformInteraction2D::allowOverlap(
    const CollisionInteractionContext2D &) const {
  return false;
}

bool OneWayPlatformInteraction2D::allowPoint(
    const CollisionInteractionContext2D &) const {
  return false;
}

bool OneWayPlatformInteraction2D::allowContact(
    const CollisionInteractionContext2D &context) const {
  return context.sensor || isAligned(context.normal, this->normal);
}

} // namespace celeste::game
