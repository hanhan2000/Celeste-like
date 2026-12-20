#include "engine/physics/shape2d.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace celeste::physics {

using namespace celeste::core;
using namespace celeste::math;

namespace {

constexpr float EPSILON = 0.000001f;

Vec2 rotateVector(const Vec2 &vector, float angle) {
  const float cosine = std::cos(angle);
  const float sine = std::sin(angle);
  return {vector.getX() * cosine - vector.getY() * sine,
          vector.getX() * sine + vector.getY() * cosine};
}

AABB2D emptyAABB() {
  return {
      {std::numeric_limits<float>::max(), std::numeric_limits<float>::max()},
      {std::numeric_limits<float>::lowest(),
       std::numeric_limits<float>::lowest()}};
}

bool raycastBox(const Vec2 &origin, const Vec2 &direction, const Vec2 &halfSize,
                float maxDistance, float &distance, Vec2 &normal) {
  float tMin = 0.0f;
  float tMax = maxDistance;
  Vec2 hitNormal{1.0f, 0.0f};

  const float origins[2] = {origin.getX(), origin.getY()};
  const float directions[2] = {direction.getX(), direction.getY()};
  const float extents[2] = {halfSize.getX(), halfSize.getY()};

  for (int axis = 0; axis < 2; axis++) {
    if (std::fabs(directions[axis]) <= EPSILON) {
      if (std::fabs(origins[axis]) > extents[axis])
        return false;
      continue;
    }

    const float inverse = 1.0f / directions[axis];
    float t1 = (-extents[axis] - origins[axis]) * inverse;
    float t2 = (extents[axis] - origins[axis]) * inverse;
    Vec2 axisNormal = axis == 0 ? Vec2{1.0f, 0.0f} : Vec2{0.0f, 1.0f};
    if (t1 > t2) {
      std::swap(t1, t2);
      axisNormal = axisNormal * -1.0f;
    }

    if (t1 > tMin) {
      tMin = t1;
      hitNormal = axisNormal * -1.0f;
    }

    tMax = std::min(tMax, t2);
    if (tMin > tMax)
      return false;
  }

  if (tMin > maxDistance)
    return false;

  distance = tMin;
  normal = hitNormal;
  return true;
}

bool raycastCircle(const Vec2 &origin, const Vec2 &direction,
                   const Vec2 &center, float radius, float maxDistance,
                   float &distance, Vec2 &normal) {
  const Vec2 toOrigin = origin - center;
  const float b = 2.0f * Vec2::dot(toOrigin, direction);
  const float c = Vec2::dot(toOrigin, toOrigin) - radius * radius;
  const float discriminant = b * b - 4.0f * c;
  if (discriminant < 0.0f)
    return false;

  const float root = std::sqrt(discriminant);
  float t = (-b - root) * 0.5f;
  if (t < 0.0f)
    t = (-b + root) * 0.5f;
  if (t < 0.0f || t > maxDistance)
    return false;

  distance = t;
  const Vec2 hitPoint = origin + direction * t;
  normal = hitPoint - center;
  if (normal.length() > EPSILON)
    normal = normal.normalized();
  else
    normal = direction * -1.0f;
  return true;
}

} // namespace

bool Shape2D::contains(const Transform2D &transform,
                       const Vec2 &worldPoint) const {
  const Vec2 localPoint = rotateVector(worldPoint - transform.getPosition(),
                                       -transform.getRotation());
  return this->containsLocal(localPoint);
}

bool Shape2D::raycast(const Transform2D &transform, const Vec2 &worldOrigin,
                      const Vec2 &worldDirection, float maxDistance,
                      float &distance, Vec2 &worldNormal) const {
  const Vec2 direction = worldDirection.normalized();
  if (direction.length() <= EPSILON)
    return false;

  const Vec2 localOrigin = rotateVector(worldOrigin - transform.getPosition(),
                                        -transform.getRotation());
  const Vec2 localDirection = rotateVector(direction, -transform.getRotation());

  float localDistance = 0.0f;
  Vec2 localNormal;
  if (!this->raycastLocal(localOrigin, localDirection, maxDistance,
                          localDistance, localNormal))
    return false;

  distance = localDistance;
  worldNormal = rotateVector(localNormal, transform.getRotation());
  return true;
}

Vec2 BoxShape2D::support(const Vec2 &direction) const {
  return {direction.getX() >= 0.0f ? this->halfSize.getX()
                                   : -this->halfSize.getX(),
          direction.getY() >= 0.0f ? this->halfSize.getY()
                                   : -this->halfSize.getY()};
}

AABB2D BoxShape2D::computeAABB(const Transform2D &transform) const {
  const Vec2 points[4] = {
      transform.transformPoint(
          {-this->halfSize.getX(), -this->halfSize.getY()}),
      transform.transformPoint({this->halfSize.getX(), -this->halfSize.getY()}),
      transform.transformPoint({this->halfSize.getX(), this->halfSize.getY()}),
      transform.transformPoint({-this->halfSize.getX(), this->halfSize.getY()}),
  };

  AABB2D result = emptyAABB();
  for (const Vec2 &point : points)
    result.expand(point);

  return result;
}

float BoxShape2D::getBoundingRadius() const { return this->halfSize.length(); }

bool BoxShape2D::containsLocal(const Vec2 &localPoint) const {
  return localPoint.getX() >= -this->halfSize.getX() &&
         localPoint.getX() < this->halfSize.getX() &&
         localPoint.getY() >= -this->halfSize.getY() &&
         localPoint.getY() < this->halfSize.getY();
}

bool BoxShape2D::raycastLocal(const Vec2 &localOrigin,
                              const Vec2 &localDirection, float maxDistance,
                              float &distance, Vec2 &localNormal) const {
  return raycastBox(localOrigin, localDirection, this->halfSize, maxDistance,
                    distance, localNormal);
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

bool CircleShape2D::containsLocal(const Vec2 &localPoint) const {
  return localPoint.length() <= this->radius;
}

bool CircleShape2D::raycastLocal(const Vec2 &localOrigin,
                                 const Vec2 &localDirection, float maxDistance,
                                 float &distance, Vec2 &localNormal) const {
  return raycastCircle(localOrigin, localDirection, {0.0f, 0.0f}, this->radius,
                       maxDistance, distance, localNormal);
}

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

bool CapsuleShape2D::containsLocal(const Vec2 &localPoint) const {
  const float y =
      std::clamp(localPoint.getY(), -this->halfHeight, this->halfHeight);
  const Vec2 closest{0.0f, y};
  return (localPoint - closest).length() <= this->radius;
}

bool CapsuleShape2D::raycastLocal(const Vec2 &localOrigin,
                                  const Vec2 &localDirection, float maxDistance,
                                  float &distance, Vec2 &localNormal) const {
  bool found = false;
  float bestDistance = maxDistance;
  Vec2 bestNormal;

  auto consider = [&](bool hit, float hitDistance, const Vec2 &hitNormal) {
    if (!hit || hitDistance > bestDistance)
      return;
    found = true;
    bestDistance = hitDistance;
    bestNormal = hitNormal;
  };

  float hitDistance = 0.0f;
  Vec2 hitNormal;
  const bool boxHit =
      raycastBox(localOrigin, localDirection, {this->radius, this->halfHeight},
                 maxDistance, hitDistance, hitNormal);
  consider(boxHit, hitDistance, hitNormal);

  const bool topHit =
      raycastCircle(localOrigin, localDirection, {0.0f, this->halfHeight},
                    this->radius, maxDistance, hitDistance, hitNormal);
  consider(topHit, hitDistance, hitNormal);

  const bool bottomHit =
      raycastCircle(localOrigin, localDirection, {0.0f, -this->halfHeight},
                    this->radius, maxDistance, hitDistance, hitNormal);
  consider(bottomHit, hitDistance, hitNormal);

  if (!found)
    return false;

  distance = bestDistance;
  localNormal = bestNormal;
  return true;
}

PolygonShape2D::PolygonShape2D(std::vector<Vec2> vertices)
    : vertices(std::move(vertices)) {
  if (this->vertices.size() < 3)
    return;

  float area = 0.0f;
  for (std::size_t i = 0; i < this->vertices.size(); i++) {
    const Vec2 &a = this->vertices[i];
    const Vec2 &b = this->vertices[(i + 1) % this->vertices.size()];
    area += Vec2::cross(a, b);
  }
  if (std::fabs(area) <= EPSILON)
    return;
  if (area < 0.0f)
    std::reverse(this->vertices.begin(), this->vertices.end());

  for (std::size_t i = 0; i < this->vertices.size(); i++) {
    const Vec2 &previous =
        this->vertices[(i + this->vertices.size() - 1) % this->vertices.size()];
    const Vec2 &current = this->vertices[i];
    const Vec2 &next = this->vertices[(i + 1) % this->vertices.size()];
    if (Vec2::cross(current - previous, next - current) < -EPSILON)
      return;
  }

  this->valid = true;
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

bool PolygonShape2D::containsLocal(const Vec2 &localPoint) const {
  if (!this->valid)
    return false;

  for (std::size_t i = 0; i < this->vertices.size(); i++) {
    const Vec2 &a = this->vertices[i];
    const Vec2 &b = this->vertices[(i + 1) % this->vertices.size()];
    if (Vec2::cross(b - a, localPoint - a) < -EPSILON)
      return false;
  }
  return true;
}

bool PolygonShape2D::raycastLocal(const Vec2 &localOrigin,
                                  const Vec2 &localDirection, float maxDistance,
                                  float &distance, Vec2 &localNormal) const {
  if (!this->valid)
    return false;

  float tEnter = 0.0f;
  float tExit = maxDistance;
  Vec2 hitNormal = localDirection * -1.0f;

  for (std::size_t i = 0; i < this->vertices.size(); i++) {
    const Vec2 &a = this->vertices[i];
    const Vec2 &b = this->vertices[(i + 1) % this->vertices.size()];
    const Vec2 edge = b - a;
    const Vec2 outward = Vec2{edge.getY(), -edge.getX()}.normalized();
    const float offset = Vec2::dot(outward, localOrigin - a);
    const float slope = Vec2::dot(outward, localDirection);

    if (std::fabs(slope) <= EPSILON) {
      if (offset > EPSILON)
        return false;
      continue;
    }

    const float t = -offset / slope;
    if (slope < 0.0f) {
      if (t > tEnter) {
        tEnter = t;
        hitNormal = outward;
      }
    } else
      tExit = std::min(tExit, t);

    if (tEnter > tExit)
      return false;
  }

  if (tEnter > maxDistance || tExit < 0.0f)
    return false;

  distance = std::max(tEnter, 0.0f);
  localNormal = hitNormal;
  return true;
}

} // namespace celeste::physics
