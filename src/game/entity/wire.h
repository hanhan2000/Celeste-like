#pragma once

#include "engine/entity/entity.h"
#include "engine/physics/vec.h"

class Wire : public Entity2D {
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
