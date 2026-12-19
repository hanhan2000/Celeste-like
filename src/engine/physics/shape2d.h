#pragma once

#include "engine/core/transform.h"
#include "engine/physics/physics_defs.h"

#include <memory>
#include <vector>

class Shape2D {
public:
  virtual ~Shape2D() = default;

  virtual Vec2 support(const Vec2 &direction) const = 0;
  virtual AABB2D computeAABB(const Transform2D &transform) const = 0;
  virtual float getBoundingRadius() const = 0;
};

class BoxShape2D : public Shape2D {
private:
  Vec2 halfSize{0.5f, 0.5f};

public:
  explicit BoxShape2D(const Vec2 &halfSize = {0.5f, 0.5f})
      : halfSize(halfSize) {}

  const Vec2 &getHalfSize() const { return this->halfSize; }

  Vec2 support(const Vec2 &direction) const override;
  AABB2D computeAABB(const Transform2D &transform) const override;
  float getBoundingRadius() const override;
};

class CircleShape2D : public Shape2D {
private:
  float radius = 0.5f;

public:
  explicit CircleShape2D(float radius = 0.5f) : radius(radius) {}

  float getRadius() const { return this->radius; }

  Vec2 support(const Vec2 &direction) const override;
  AABB2D computeAABB(const Transform2D &transform) const override;
  float getBoundingRadius() const override;
};

class CapsuleShape2D : public Shape2D {
private:
  float radius = 0.25f;
  float halfHeight = 0.5f;

public:
  CapsuleShape2D(float radius = 0.25f, float halfHeight = 0.5f)
      : radius(radius), halfHeight(halfHeight) {}

  float getRadius() const { return this->radius; }
  float getHalfHeight() const { return this->halfHeight; }

  Vec2 support(const Vec2 &direction) const override;
  AABB2D computeAABB(const Transform2D &transform) const override;
  float getBoundingRadius() const override;
};

class PolygonShape2D : public Shape2D {
private:
  std::vector<Vec2> vertices;

public:
  explicit PolygonShape2D(std::vector<Vec2> vertices = {})
      : vertices(std::move(vertices)) {}

  const std::vector<Vec2> &getVertices() const { return this->vertices; }

  Vec2 support(const Vec2 &direction) const override;
  AABB2D computeAABB(const Transform2D &transform) const override;
  float getBoundingRadius() const override;
};

using Shape2DPtr = std::shared_ptr<Shape2D>;
