#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"

class Transform2D {
private:
  Vec2 position;
  float rotation = 0.0f;

public:
  Transform2D() = default;
  explicit Transform2D(const Vec2 &position) : position(position) {}

  const Vec2 &getPosition() const { return this->position; }
  void setPosition(const Vec2 &position) { this->position = position; }

  float getRotation() const { return this->rotation; }
  void setRotation(float rotation) { this->rotation = rotation; }

  void translate(const Vec2 &delta) { this->position += delta; }

  Vec2 transformPoint(const Vec2 &point) const;
  Vec2 transformDirection(const Vec2 &direction) const;

  Transform2D operator*(const Transform2D &other) const;
};

class Transform3D {
private:
  Vec3 position;
  Quat rotation;
  Vec3 scale{1.0f, 1.0f, 1.0f};

public:
  Transform3D() = default;

  const Vec3 &getPosition() const { return this->position; }
  void setPosition(const Vec3 &position) { this->position = position; }

  const Quat &getRotation() const { return this->rotation; }
  void setRotation(const Quat &rotation) { this->rotation = rotation; }

  const Vec3 &getScale() const { return this->scale; }
  void setScale(const Vec3 &scale) { this->scale = scale; }

  Mat4 getModelMatrix() const {
    return Mat4::translate(this->position) * Mat4::rotate(this->rotation) *
           Mat4::scale(this->scale);
  }
};
