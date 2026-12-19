#pragma once

#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

class Wire : public Decorator {
private:
  Vec2 endOffset;

  float phaseX = 0.0f;
  float phaseY = 0.0f;
  float previousTime = 0.0f;
  float time = 0.0f;
  float renderTime = 0.0f;

  bool above = false;

public:
  Wire(const Vec2 &from, const Vec2 &to, bool above);

  void update(float dt) override;

  void present(float alpha) override;

  void draw(Canvas2D &canvas) override;
};
