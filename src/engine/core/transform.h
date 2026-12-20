#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"

namespace celeste::core {

class Transform2D {
private:
  math::Vec2 position;
  float rotation = 0.0f;

public:
  Transform2D() = default;
  explicit Transform2D(const math::Vec2 &position) : position(position) {}

  const math::Vec2 &getPosition() const { return this->position; }
  void setPosition(const math::Vec2 &position) { this->position = position; }

  float getRotation() const { return this->rotation; }
  void setRotation(float rotation) { this->rotation = rotation; }

  void translate(const math::Vec2 &delta) { this->position += delta; }

  math::Vec2 transformPoint(const math::Vec2 &point) const;
  math::Vec2 transformDirection(const math::Vec2 &direction) const;

  Transform2D operator*(const Transform2D &other) const;
};

class Transform3D {
private:
  math::Vec3 position;
  math::Quat rotation;
  math::Vec3 scale{1.0f, 1.0f, 1.0f};

public:
  Transform3D() = default;

  const math::Vec3 &getPosition() const { return this->position; }
  void setPosition(const math::Vec3 &position) { this->position = position; }

  const math::Quat &getRotation() const { return this->rotation; }
  void setRotation(const math::Quat &rotation) { this->rotation = rotation; }

  const math::Vec3 &getScale() const { return this->scale; }
  void setScale(const math::Vec3 &scale) { this->scale = scale; }

  math::Mat4 getModelMatrix() const {
    return math::Mat4::translate(this->position) * math::Mat4::rotate(this->rotation) *
           math::Mat4::scale(this->scale);
  }
};

} // namespace celeste::core
