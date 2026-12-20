#pragma once

#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class Wire : public Decorator {
private:
  math::Vec2 endOffset;

  float phaseX = 0.0f;
  float phaseY = 0.0f;
  float previousTime = 0.0f;
  float time = 0.0f;
  float renderTime = 0.0f;

  bool above = false;

public:
  Wire(const math::Vec2 &from, const math::Vec2 &to, bool above);

  void update(float dt) override;

  void present(float alpha) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
