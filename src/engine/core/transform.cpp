#include "engine/core/transform.h"

#include <cmath>

namespace celeste::core {

using namespace celeste::math;

Vec2 Transform2D::transformDirection(const Vec2 &direction) const {
  const float cosine = std::cos(this->rotation);
  const float sine = std::sin(this->rotation);

  return {direction.getX() * cosine - direction.getY() * sine,
          direction.getX() * sine + direction.getY() * cosine};
}

Vec2 Transform2D::transformPoint(const Vec2 &point) const {
  return this->position + this->transformDirection(point);
}

Transform2D Transform2D::operator*(const Transform2D &other) const {
  Transform2D result;
  result.position = this->position + this->transformDirection(other.position);
  result.rotation = this->rotation + other.rotation;
  return result;
}

} // namespace celeste::core
