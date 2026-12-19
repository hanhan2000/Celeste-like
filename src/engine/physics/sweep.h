#pragma once

#include "engine/physics/vec.h"

struct SweepHit2D {
  bool hit = false;
  float time = 1.0f;
  Vec2 normal;
  Vec2 topLeft;
};

SweepHit2D sweepAABB(const Vec2 &from, const Vec2 &size, const Vec2 &motion,
                     const Vec2 &otherTopLeft, const Vec2 &otherSize);
