#include "engine/physics/shape2d.h"

#include <limits>

namespace {

AABB2D emptyAABB() {
  return {{std::numeric_limits<float>::max(), std::numeric_limits<float>::max()},
          {std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest()}};
}

} // namespace

Vec2 BoxShape2D::support(const Vec2 &direction) const {
  return {direction.getX() >= 0.0f ? this->halfSize.getX()
                                    : -this->halfSize.getX(),
          direction.getY() >= 0.0f ? this->halfSize.getY()
                                    : -this->halfSize.getY()};
}

AABB2D BoxShape2D::computeAABB(const Transform2D &transform) const {
  const Vec2 points[4] = {
      transform.transformPoint({-this->halfSize.getX(), -this->halfSize.getY()}),
      transform.transformPoint({this->halfSize.getX(), -this->halfSize.getY()}),
      transform.transformPoint({this->halfSize.getX(), this->halfSize.getY()}),
      transform.transformPoint({-this->halfSize.getX(), this->halfSize.getY()}),
  };

  AABB2D result = emptyAABB();
  for (const Vec2 &point : points)
    result.expand(point);

  return result;
}

float BoxShape2D::getBoundingRadius() const {
  return this->halfSize.length();
}

Vec2 CircleShape2D::support(const Vec2 &direction) const {
  const Vec2 normalized = direction.normalized();
  return normalized * this->radius;
}

AABB2D CircleShape2D::computeAABB(const Transform2D &transform) const {
  const Vec2 center = transform.getPosition();
  const Vec2 extent{this->radius, this->radius};
  return {center - extent, center + extent};
}

float CircleShape2D::getBoundingRadius() const { return this->radius; }

Vec2 CapsuleShape2D::support(const Vec2 &direction) const {
  const Vec2 endpoint{0.0f, direction.getY() >= 0.0f ? this->halfHeight
                                                      : -this->halfHeight};
  return endpoint + direction.normalized() * this->radius;
}

AABB2D CapsuleShape2D::computeAABB(const Transform2D &transform) const {
  const Vec2 top = transform.transformPoint({0.0f, this->halfHeight});
  const Vec2 bottom = transform.transformPoint({0.0f, -this->halfHeight});
  const Vec2 extent{this->radius, this->radius};

  AABB2D result = emptyAABB();
  result.expand(top - extent);
  result.expand(top + extent);
  result.expand(bottom - extent);
  result.expand(bottom + extent);
  return result;
}

float CapsuleShape2D::getBoundingRadius() const {
  return this->radius + this->halfHeight;
}

Vec2 PolygonShape2D::support(const Vec2 &direction) const {
  if (this->vertices.empty())
    return {};

  Vec2 best = this->vertices.front();
  float bestProjection = Vec2::dot(best, direction);

  for (const Vec2 &vertex : this->vertices) {
    const float projection = Vec2::dot(vertex, direction);
    if (projection > bestProjection) {
      bestProjection = projection;
      best = vertex;
    }
  }

  return best;
}

AABB2D PolygonShape2D::computeAABB(const Transform2D &transform) const {
  AABB2D result = emptyAABB();
  for (const Vec2 &vertex : this->vertices)
    result.expand(transform.transformPoint(vertex));
  return result;
}

float PolygonShape2D::getBoundingRadius() const {
  float radius = 0.0f;
  for (const Vec2 &vertex : this->vertices)
    radius = std::max(radius, vertex.length());
  return radius;
}
