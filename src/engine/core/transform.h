#pragma once

#include "engine/physics/vec.h"

class Transform2D {
private:
  Vec2 position;

public:
  Transform2D() = default;
  explicit Transform2D(const Vec2 &position) : position(position) {}

  const Vec2 &getPosition() const { return this->position; }
  void setPosition(const Vec2 &position) { this->position = position; }

  void translate(const Vec2 &delta) { this->position += delta; }
};
