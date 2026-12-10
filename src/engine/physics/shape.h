#pragma once

#include "engine/physics/vec.h"

class Shape {
public:
  virtual ~Shape() = default;
};

class Shape2D : public Shape {
public:
  virtual Vec2 getHalfSize() const = 0;

  virtual float getBoudingRadius() const = 0;

  virtual bool overlape(const Shape2D &other, Vec2 offset) const = 0;
};

class Shape3D {};

class BoxShape2D {
private:
  Vec2 halfSize;
};
