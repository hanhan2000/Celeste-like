#include "engine/physics/sweep.h"

#include <algorithm>
#include <limits>

SweepHit2D sweepAABB(const Vec2 &from, const Vec2 &size, const Vec2 &motion,
                     const Vec2 &otherTopLeft, const Vec2 &otherSize) {
  SweepHit2D result;

  if (motion.getX() == 0.0f && motion.getY() == 0.0f)
    return result;

  const Vec2 fromMax = from + size;
  const Vec2 otherMin = otherTopLeft;
  const Vec2 otherMax = otherTopLeft + otherSize;

  float entry = -std::numeric_limits<float>::infinity();
  float exit = 1.0f;
  int axis = -1;

  if (motion.getX() == 0.0f) {
    if (fromMax.getX() <= otherMin.getX() || from.getX() >= otherMax.getX())
      return result;
  } else {
    const float entryDistance =
        motion.getX() > 0.0f ? otherMin.getX() - fromMax.getX()
                             : otherMax.getX() - from.getX();
    const float exitDistance =
        motion.getX() > 0.0f ? otherMax.getX() - from.getX()
                             : otherMin.getX() - fromMax.getX();
    const float axisEntry = entryDistance / motion.getX();
    const float axisExit = exitDistance / motion.getX();

    if (axisEntry > entry) {
      entry = axisEntry;
      axis = 0;
    }

    exit = std::min(exit, axisExit);

    if (entry > exit)
      return result;
  }

  if (motion.getY() == 0.0f) {
    if (fromMax.getY() <= otherMin.getY() || from.getY() >= otherMax.getY())
      return result;
  } else {
    const float entryDistance =
        motion.getY() > 0.0f ? otherMin.getY() - fromMax.getY()
                             : otherMax.getY() - from.getY();
    const float exitDistance =
        motion.getY() > 0.0f ? otherMax.getY() - from.getY()
                             : otherMin.getY() - fromMax.getY();
    const float axisEntry = entryDistance / motion.getY();
    const float axisExit = exitDistance / motion.getY();

    if (axisEntry > entry) {
      entry = axisEntry;
      axis = 1;
    }

    exit = std::min(exit, axisExit);

    if (entry > exit)
      return result;
  }

  if (exit <= 0.0f || entry > 1.0f)
    return result;

  const bool overlap = entry < 0.0f;
  const float time = overlap ? 0.0f : entry;

  result.hit = true;
  result.time = time;
  result.topLeft = from + motion * time;

  if (axis == 0)
    result.normal =
        motion.getX() > 0.0f ? Vec2{-1.0f, 0.0f} : Vec2{1.0f, 0.0f};
  else
    result.normal =
        motion.getY() > 0.0f ? Vec2{0.0f, -1.0f} : Vec2{0.0f, 1.0f};

  if (overlap)
    return result;

  if (axis == 0) {
    result.topLeft.setX(motion.getX() > 0.0f ? otherMin.getX() - size.getX()
                                             : otherMax.getX());
  } else {
    result.topLeft.setY(motion.getY() > 0.0f ? otherMin.getY() - size.getY()
                                             : otherMax.getY());
  }

  return result;
}
