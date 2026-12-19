#pragma once

#include "engine/core/transform.h"
#include "engine/physics/physics_defs.h"

#include <memory>
#include <vector>

class Shape3D {
public:
  virtual ~Shape3D() = default;

  virtual Vec3 support(const Vec3 &direction) const = 0;
  virtual AABB3D computeAABB(const Transform3D &transform) const = 0;
  virtual float getBoundingRadius() const = 0;
};

class BoxShape3D : public Shape3D {
private:
  Vec3 halfExtents{0.5f, 0.5f, 0.5f};

public:
  explicit BoxShape3D(const Vec3 &halfExtents = {0.5f, 0.5f, 0.5f})
      : halfExtents(halfExtents) {}

  const Vec3 &getHalfExtents() const { return this->halfExtents; }

  Vec3 support(const Vec3 &direction) const override;
  AABB3D computeAABB(const Transform3D &transform) const override;
  float getBoundingRadius() const override;
};

class SphereShape3D : public Shape3D {
private:
  float radius = 0.5f;

public:
  explicit SphereShape3D(float radius = 0.5f) : radius(radius) {}

  float getRadius() const { return this->radius; }

  Vec3 support(const Vec3 &direction) const override;
  AABB3D computeAABB(const Transform3D &transform) const override;
  float getBoundingRadius() const override;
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

  Vec3 support(const Vec3 &direction) const override;
  AABB3D computeAABB(const Transform3D &transform) const override;
  float getBoundingRadius() const override;
};

class ConvexHullShape3D : public Shape3D {
private:
  std::vector<Vec3> vertices;

public:
  explicit ConvexHullShape3D(std::vector<Vec3> vertices = {})
      : vertices(std::move(vertices)) {}

  const std::vector<Vec3> &getVertices() const { return this->vertices; }

  Vec3 support(const Vec3 &direction) const override;
  AABB3D computeAABB(const Transform3D &transform) const override;
  float getBoundingRadius() const override;
};

using Shape3DPtr = std::shared_ptr<Shape3D>;
