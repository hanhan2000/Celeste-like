#include "engine/physics/shape3d.h"

#include <limits>

namespace {

AABB3D emptyAABB() {
  return {{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
           std::numeric_limits<float>::max()},
          {std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest()}};
}

} // namespace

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
            transform.getPosition() +
            transform.getRotation().rotate(local);
        result.expand(point);
      }
    }
  }
  return result;
}

float BoxShape3D::getBoundingRadius() const {
  return this->halfExtents.length();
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

Vec3 CapsuleShape3D::support(const Vec3 &direction) const {
  const Vec3 endpoint{0.0f, direction.y >= 0.0f ? this->halfHeight
                                                : -this->halfHeight,
                      0.0f};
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
