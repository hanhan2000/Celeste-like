#pragma once

#include "engine/core/transform.h"
#include "engine/physics/physics_defs.h"

#include <memory>
#include <vector>

namespace celeste::physics {

class Shape2D {
public:
  virtual ~Shape2D() = default;

  virtual math::Vec2 support(const math::Vec2 &direction) const = 0;
  virtual AABB2D computeAABB(const core::Transform2D &transform) const = 0;
  virtual float getBoundingRadius() const = 0;

  bool contains(const core::Transform2D &transform, const math::Vec2 &worldPoint) const;
  bool raycast(const core::Transform2D &transform, const math::Vec2 &worldOrigin,
               const math::Vec2 &worldDirection, float maxDistance, float &distance,
               math::Vec2 &worldNormal) const;

protected:
  virtual bool containsLocal(const math::Vec2 &localPoint) const = 0;
  virtual bool raycastLocal(const math::Vec2 &localOrigin, const math::Vec2 &localDirection,
                            float maxDistance, float &distance,
                            math::Vec2 &localNormal) const = 0;
};

class BoxShape2D : public Shape2D {
private:
  math::Vec2 halfSize{0.5f, 0.5f};

public:
  explicit BoxShape2D(const math::Vec2 &halfSize = {0.5f, 0.5f})
      : halfSize(halfSize) {}

  const math::Vec2 &getHalfSize() const { return this->halfSize; }

  math::Vec2 support(const math::Vec2 &direction) const override;
  AABB2D computeAABB(const core::Transform2D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec2 &localPoint) const override;
  bool raycastLocal(const math::Vec2 &localOrigin, const math::Vec2 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec2 &localNormal) const override;
};

class CircleShape2D : public Shape2D {
private:
  float radius = 0.5f;

public:
  explicit CircleShape2D(float radius = 0.5f) : radius(radius) {}

  float getRadius() const { return this->radius; }

  math::Vec2 support(const math::Vec2 &direction) const override;
  AABB2D computeAABB(const core::Transform2D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec2 &localPoint) const override;
  bool raycastLocal(const math::Vec2 &localOrigin, const math::Vec2 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec2 &localNormal) const override;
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

  math::Vec2 support(const math::Vec2 &direction) const override;
  AABB2D computeAABB(const core::Transform2D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec2 &localPoint) const override;
  bool raycastLocal(const math::Vec2 &localOrigin, const math::Vec2 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec2 &localNormal) const override;
};

class PolygonShape2D : public Shape2D {
private:
  std::vector<math::Vec2> vertices;
  bool valid = false;

public:
  explicit PolygonShape2D(std::vector<math::Vec2> vertices = {});

  const std::vector<math::Vec2> &getVertices() const { return this->vertices; }
  bool isValid() const { return this->valid; }

  math::Vec2 support(const math::Vec2 &direction) const override;
  AABB2D computeAABB(const core::Transform2D &transform) const override;
  float getBoundingRadius() const override;

protected:
  bool containsLocal(const math::Vec2 &localPoint) const override;
  bool raycastLocal(const math::Vec2 &localOrigin, const math::Vec2 &localDirection,
                    float maxDistance, float &distance,
                    math::Vec2 &localNormal) const override;
};

using Shape2DPtr = std::shared_ptr<Shape2D>;

} // namespace celeste::physics
