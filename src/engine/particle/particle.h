#pragma once

#include "engine/math/vec.h"

class Canvas2D;

class Particle {
protected:
  Vec2 position;
  Vec2 previousPosition;
  Vec2 renderPosition;
  Vec2 velocity;

  float age = 0.0f;
  float previousAge = 0.0f;
  float renderAge = 0.0f;
  float lifetime = 0.0f;

  bool alive = true;

public:
  virtual ~Particle() = default;

  virtual void update(float dt) = 0;
  virtual void draw(Canvas2D &canvas, int depth) = 0;

  void present(float alpha) {
    this->renderPosition =
        this->previousPosition +
        (this->position - this->previousPosition) * alpha;
    this->renderAge =
        this->previousAge + (this->age - this->previousAge) * alpha;
  }

  bool isAlive() const { return this->alive; }
  void kill() { this->alive = false; }
};
