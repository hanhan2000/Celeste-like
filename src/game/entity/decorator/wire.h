#pragma once

#include "engine/physics/vec.h"
#include "game/entity/decorator/decorator.h"

class Wire : public Decorator {
private:
  Vec2 endOffset;

  float phaseX = 0.0f;
  float phaseY = 0.0f;
  float time = 0.0f;

  bool above = false;

public:
  Wire(const Vec2 &from, const Vec2 &to, bool above);

  void update(float dt) override;

  void draw(Paint &paint) override;
};
