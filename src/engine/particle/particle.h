#pragma once

#include "engine/math/vec.h"

namespace celeste::render {
class Canvas2D;
}

namespace celeste::particle {

class Particle {
protected:
  math::Vec2 position;
  math::Vec2 previousPosition;
  math::Vec2 renderPosition;
  math::Vec2 velocity;

  float age = 0.0f;
  float previousAge = 0.0f;
  float renderAge = 0.0f;
  float lifetime = 0.0f;

  bool alive = true;

public:
  virtual ~Particle() = default;

  virtual void update(float dt) = 0;
  virtual void draw(render::Canvas2D &canvas, int depth) = 0;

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

} // namespace celeste::particle
