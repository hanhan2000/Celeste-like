#pragma once

#include "engine/core/transform.h"
#include "engine/physics/physics_defs.h"

#include <memory>
#include <vector>

namespace celeste::physics {

class Shape3D {
public:
  virtual ~Shape3D() = default;

  virtual math::Vec3 support(const math::Vec3 &direction) const = 0;
  virtual AABB3D computeAABB(const core::Transform3D &transform) const = 0;
  virtual float getBoundingRadius() const = 0;

  bool contains(const core::Transform3D &transform, const math::Vec3 &worldPoint) const;
  bool raycast(const core::Transform3D &transform, const math::Vec3 &worldOrigin,
               const math::Vec3 &worldDirection, float maxDistance, float &distance,
               math::Vec3 &worldNormal) const;

protected:
  virtual bool containsLocal(const math::Vec3 &localPoint) const = 0;
  virtual bool raycastLocal(const math::Vec3 &localOrigin, const math::Vec3 &localDirection,
                            float maxDistance, float &distance,
                            math::Vec3 &localNormal) const = 0;
};

class BoxShape3D : public Shape3D {
private:
  math::Vec3 halfExtents{0.5f, 0.5f, 0.5f};

public:
  explicit BoxShape3D(const math::Vec3 &halfExtents = {0.5f, 0.5f, 0.5f})
      : halfExtents(halfExtents) {}

  const math::Vec3 &getHalfExtents() const { return this->halfExtents; }

  math::Vec3 support(const math::Vec3 &direction) const override;
  AABB3D computeAABB(const core::Transform3D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec3 &localPoint) const override;
  bool raycastLocal(const math::Vec3 &localOrigin, const math::Vec3 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec3 &localNormal) const override;
};

class SphereShape3D : public Shape3D {
private:
  float radius = 0.5f;

public:
  explicit SphereShape3D(float radius = 0.5f) : radius(radius) {}

  float getRadius() const { return this->radius; }

  math::Vec3 support(const math::Vec3 &direction) const override;
  AABB3D computeAABB(const core::Transform3D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec3 &localPoint) const override;
  bool raycastLocal(const math::Vec3 &localOrigin, const math::Vec3 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec3 &localNormal) const override;
};

class CapsuleShape3D : public Shape3D {
private:
  float radius = 0.25f;
  float halfHeight = 0.5f;

public:
  CapsuleShape3D(float radius = 0.25f, float halfHeight = 0.5f)
      : radius(radius), halfHeight(halfHeight) {}

  float getRadius() const { return this->radius; }
  float getHalfHeight() const { return this->halfHeight; }

  math::Vec3 support(const math::Vec3 &direction) const override;
  AABB3D computeAABB(const core::Transform3D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec3 &localPoint) const override;
  bool raycastLocal(const math::Vec3 &localOrigin, const math::Vec3 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec3 &localNormal) const override;
};

class ConvexHullShape3D : public Shape3D {
private:
  struct Plane {
    math::Vec3 normal;
    float offset = 0.0f;
  };

  std::vector<math::Vec3> vertices;
  std::vector<Plane> planes;

public:
  explicit ConvexHullShape3D(std::vector<math::Vec3> vertices = {});

  const std::vector<math::Vec3> &getVertices() const { return this->vertices; }
  bool isValid() const { return !this->planes.empty(); }

  math::Vec3 support(const math::Vec3 &direction) const override;
  AABB3D computeAABB(const core::Transform3D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec3 &localPoint) const override;
  bool raycastLocal(const math::Vec3 &localOrigin, const math::Vec3 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec3 &localNormal) const override;
};

using Shape3DPtr = std::shared_ptr<Shape3D>;

} // namespace celeste::physics
