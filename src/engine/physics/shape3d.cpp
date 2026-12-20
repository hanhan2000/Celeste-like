#include "engine/physics/shape3d.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace celeste::physics {

using namespace celeste::core;
using namespace celeste::math;

namespace {

constexpr float EPSILON = 0.000001f;

AABB3D emptyAABB() {
  return {{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
           std::numeric_limits<float>::max()},
          {std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest()}};
}

bool raycastBox3D(const Vec3 &origin, const Vec3 &direction,
                  const Vec3 &halfExtents, float maxDistance, float &distance,
                  Vec3 &normal) {
  const float origins[3] = {origin.x, origin.y, origin.z};
  const float directions[3] = {direction.x, direction.y, direction.z};
  const float extents[3] = {halfExtents.x, halfExtents.y, halfExtents.z};
  float tMin = 0.0f;
  float tMax = maxDistance;
  Vec3 hitNormal{1.0f, 0.0f, 0.0f};

  for (int axis = 0; axis < 3; axis++) {
    if (std::fabs(directions[axis]) <= EPSILON) {
      if (std::fabs(origins[axis]) > extents[axis])
        return false;
      continue;
    }

    const float inverse = 1.0f / directions[axis];
    float t1 = (-extents[axis] - origins[axis]) * inverse;
    float t2 = (extents[axis] - origins[axis]) * inverse;
    Vec3 axisNormal{0.0f, 0.0f, 0.0f};
    if (axis == 0)
      axisNormal = {1.0f, 0.0f, 0.0f};
    else if (axis == 1)
      axisNormal = {0.0f, 1.0f, 0.0f};
    else
      axisNormal = {0.0f, 0.0f, 1.0f};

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

bool raycastSphere3D(const Vec3 &origin, const Vec3 &direction,
                     const Vec3 &center, float radius, float maxDistance,
                     float &distance, Vec3 &normal) {
  const Vec3 toOrigin = origin - center;
  const float b = 2.0f * Vec3::dot(toOrigin, direction);
  const float c = Vec3::dot(toOrigin, toOrigin) - radius * radius;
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
  const Vec3 hitPoint = origin + direction * t;
  normal = hitPoint - center;
  if (normal.length() > EPSILON)
    normal = normal.normalized();
  else
    normal = direction * -1.0f;
  return true;
}

bool raycastCylinderY(const Vec3 &origin, const Vec3 &direction, float radius,
                      float halfHeight, float maxDistance, float &distance,
                      Vec3 &normal) {
  const float a = direction.x * direction.x + direction.z * direction.z;
  if (a <= EPSILON)
    return false;

  const float b = 2.0f * (origin.x * direction.x + origin.z * direction.z);
  const float c = origin.x * origin.x + origin.z * origin.z - radius * radius;
  const float discriminant = b * b - 4.0f * a * c;
  if (discriminant < 0.0f)
    return false;

  const float root = std::sqrt(discriminant);
  const float roots[2] = {(-b - root) / (2.0f * a), (-b + root) / (2.0f * a)};
  for (float t : roots) {
    if (t < 0.0f || t > maxDistance)
      continue;

    const float y = origin.y + direction.y * t;
    if (y < -halfHeight - EPSILON || y > halfHeight + EPSILON)
      continue;

    distance = t;
    const Vec3 hitPoint = origin + direction * t;
    normal = Vec3{hitPoint.x, 0.0f, hitPoint.z};
    if (normal.length() > EPSILON)
      normal = normal.normalized();
    else
      normal = direction * -1.0f;
    return true;
  }

  return false;
}

} // namespace

bool Shape3D::contains(const Transform3D &transform,
                       const Vec3 &worldPoint) const {
  const Vec3 localPoint = transform.getRotation().conjugate().rotate(
      worldPoint - transform.getPosition());
  return this->containsLocal(localPoint);
}

bool Shape3D::raycast(const Transform3D &transform, const Vec3 &worldOrigin,
                      const Vec3 &worldDirection, float maxDistance,
                      float &distance, Vec3 &worldNormal) const {
  const Vec3 direction = worldDirection.normalized();
  if (direction.length() <= EPSILON)
    return false;

  const Quat inverse = transform.getRotation().conjugate();
  const Vec3 localOrigin =
      inverse.rotate(worldOrigin - transform.getPosition());
  const Vec3 localDirection = inverse.rotate(direction);

  float localDistance = 0.0f;
  Vec3 localNormal;
  if (!this->raycastLocal(localOrigin, localDirection, maxDistance,
                          localDistance, localNormal))
    return false;

  distance = localDistance;
  worldNormal = transform.getRotation().rotate(localNormal);
  return true;
}

Vec3 BoxShape3D::support(const Vec3 &direction) const {
  return {direction.x >= 0.0f ? this->halfExtents.x : -this->halfExtents.x,
          direction.y >= 0.0f ? this->halfExtents.y : -this->halfExtents.y,
          direction.z >= 0.0f ? this->halfExtents.z : -this->halfExtents.z};
}

AABB3D BoxShape3D::computeAABB(const Transform3D &transform) const {
  AABB3D result = emptyAABB();
  for (int x = 0; x < 2; x++) {
    for (int y = 0; y < 2; y++) {
      for (int z = 0; z < 2; z++) {
        const Vec3 local{x == 0 ? -this->halfExtents.x : this->halfExtents.x,
                         y == 0 ? -this->halfExtents.y : this->halfExtents.y,
                         z == 0 ? -this->halfExtents.z : this->halfExtents.z};
        const Vec3 point =
            transform.getPosition() + transform.getRotation().rotate(local);
        result.expand(point);
      }
    }
  }
  return result;
}

float BoxShape3D::getBoundingRadius() const {
  return this->halfExtents.length();
}

bool BoxShape3D::containsLocal(const Vec3 &localPoint) const {
  return localPoint.x >= -this->halfExtents.x &&
         localPoint.x < this->halfExtents.x &&
         localPoint.y >= -this->halfExtents.y &&
         localPoint.y < this->halfExtents.y &&
         localPoint.z >= -this->halfExtents.z &&
         localPoint.z < this->halfExtents.z;
}

bool BoxShape3D::raycastLocal(const Vec3 &localOrigin,
                              const Vec3 &localDirection, float maxDistance,
                              float &distance, Vec3 &localNormal) const {
  return raycastBox3D(localOrigin, localDirection, this->halfExtents,
                      maxDistance, distance, localNormal);
}

Vec3 SphereShape3D::support(const Vec3 &direction) const {
  return direction.normalized() * this->radius;
}

AABB3D SphereShape3D::computeAABB(const Transform3D &transform) const {
  const Vec3 center = transform.getPosition();
  const Vec3 extent{this->radius, this->radius, this->radius};
  return {center - extent, center + extent};
}

float SphereShape3D::getBoundingRadius() const { return this->radius; }

bool SphereShape3D::containsLocal(const Vec3 &localPoint) const {
  return localPoint.length() <= this->radius;
}

bool SphereShape3D::raycastLocal(const Vec3 &localOrigin,
                                 const Vec3 &localDirection, float maxDistance,
                                 float &distance, Vec3 &localNormal) const {
  return raycastSphere3D(localOrigin, localDirection, {}, this->radius,
                         maxDistance, distance, localNormal);
}

Vec3 CapsuleShape3D::support(const Vec3 &direction) const {
  const Vec3 endpoint{
      0.0f, direction.y >= 0.0f ? this->halfHeight : -this->halfHeight, 0.0f};
  return endpoint + direction.normalized() * this->radius;
}

AABB3D CapsuleShape3D::computeAABB(const Transform3D &transform) const {
  const Vec3 top =
      transform.getPosition() +
      transform.getRotation().rotate({0.0f, this->halfHeight, 0.0f});
  const Vec3 bottom =
      transform.getPosition() +
      transform.getRotation().rotate({0.0f, -this->halfHeight, 0.0f});
  const Vec3 extent{this->radius, this->radius, this->radius};

  AABB3D result = emptyAABB();
  result.expand(top - extent);
  result.expand(top + extent);
  result.expand(bottom - extent);
  result.expand(bottom + extent);
  return result;
}

float CapsuleShape3D::getBoundingRadius() const {
  return this->radius + this->halfHeight;
}

bool CapsuleShape3D::containsLocal(const Vec3 &localPoint) const {
  const float y = std::clamp(localPoint.y, -this->halfHeight, this->halfHeight);
  const Vec3 closest{0.0f, y, 0.0f};
  return (localPoint - closest).length() <= this->radius;
}

bool CapsuleShape3D::raycastLocal(const Vec3 &localOrigin,
                                  const Vec3 &localDirection, float maxDistance,
                                  float &distance, Vec3 &localNormal) const {
  bool found = false;
  float bestDistance = maxDistance;
  Vec3 bestNormal;

  auto consider = [&](bool hit, float hitDistance, const Vec3 &hitNormal) {
    if (!hit || hitDistance > bestDistance)
      return;
    found = true;
    bestDistance = hitDistance;
    bestNormal = hitNormal;
  };

  float hitDistance = 0.0f;
  Vec3 hitNormal;
  const bool cylinderHit =
      raycastCylinderY(localOrigin, localDirection, this->radius,
                       this->halfHeight, maxDistance, hitDistance, hitNormal);
  consider(cylinderHit, hitDistance, hitNormal);

  const bool topHit = raycastSphere3D(
      localOrigin, localDirection, {0.0f, this->halfHeight, 0.0f}, this->radius,
      maxDistance, hitDistance, hitNormal);
  consider(topHit, hitDistance, hitNormal);

  const bool bottomHit = raycastSphere3D(
      localOrigin, localDirection, {0.0f, -this->halfHeight, 0.0f},
      this->radius, maxDistance, hitDistance, hitNormal);
  consider(bottomHit, hitDistance, hitNormal);

  if (!found)
    return false;

  distance = bestDistance;
  localNormal = bestNormal;
  return true;
}

ConvexHullShape3D::ConvexHullShape3D(std::vector<Vec3> vertices)
    : vertices(std::move(vertices)) {
  if (this->vertices.size() < 4)
    return;

  for (std::size_t i = 0; i < this->vertices.size(); i++) {
    for (std::size_t j = i + 1; j < this->vertices.size(); j++) {
      for (std::size_t k = j + 1; k < this->vertices.size(); k++) {
        const Vec3 &a = this->vertices[i];
        const Vec3 &b = this->vertices[j];
        const Vec3 &c = this->vertices[k];
        Vec3 normal = Vec3::cross(b - a, c - a);
        if (normal.length() <= EPSILON)
          continue;
        normal = normal.normalized();

        float minimum = std::numeric_limits<float>::max();
        float maximum = std::numeric_limits<float>::lowest();
        for (const Vec3 &vertex : this->vertices) {
          const float side = Vec3::dot(normal, vertex - a);
          minimum = std::min(minimum, side);
          maximum = std::max(maximum, side);
        }

        Vec3 outward;
        if (minimum >= -EPSILON)
          outward = normal * -1.0f;
        else if (maximum <= EPSILON)
          outward = normal;
        else
          continue;

        const float offset = Vec3::dot(outward, a);
        bool duplicate = false;
        for (const Plane &plane : this->planes) {
          if (Vec3::dot(plane.normal, outward) > 1.0f - EPSILON &&
              std::fabs(plane.offset - offset) <= EPSILON) {
            duplicate = true;
            break;
          }
        }
        if (!duplicate)
          this->planes.push_back({outward, offset});
      }
    }
  }
}

Vec3 ConvexHullShape3D::support(const Vec3 &direction) const {
  if (this->vertices.empty())
    return {};

  Vec3 best = this->vertices.front();
  float bestProjection = Vec3::dot(best, direction);

  for (const Vec3 &vertex : this->vertices) {
    const float projection = Vec3::dot(vertex, direction);
    if (projection > bestProjection) {
      bestProjection = projection;
      best = vertex;
    }
  }

  return best;
}

AABB3D ConvexHullShape3D::computeAABB(const Transform3D &transform) const {
  AABB3D result = emptyAABB();
  for (const Vec3 &vertex : this->vertices) {
    const Vec3 point =
        transform.getPosition() + transform.getRotation().rotate(vertex);
    result.expand(point);
  }
  return result;
}

float ConvexHullShape3D::getBoundingRadius() const {
  float radius = 0.0f;
  for (const Vec3 &vertex : this->vertices)
    radius = std::max(radius, vertex.length());
  return radius;
}

bool ConvexHullShape3D::containsLocal(const Vec3 &localPoint) const {
  if (this->planes.empty())
    return false;

  for (const Plane &plane : this->planes) {
    if (Vec3::dot(plane.normal, localPoint) > plane.offset + EPSILON)
      return false;
  }
  return true;
}

bool ConvexHullShape3D::raycastLocal(const Vec3 &localOrigin,
                                     const Vec3 &localDirection,
                                     float maxDistance, float &distance,
                                     Vec3 &localNormal) const {
  if (this->planes.empty())
    return false;

  float tEnter = 0.0f;
  float tExit = maxDistance;
  Vec3 hitNormal = localDirection * -1.0f;

  for (const Plane &plane : this->planes) {
    const float denominator = Vec3::dot(plane.normal, localDirection);
    const float offset = Vec3::dot(plane.normal, localOrigin) - plane.offset;

    if (std::fabs(denominator) <= EPSILON) {
      if (offset > EPSILON)
        return false;
      continue;
    }

    const float t = -offset / denominator;
    if (denominator < 0.0f) {
      if (t > tEnter) {
        tEnter = t;
        hitNormal = plane.normal;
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
