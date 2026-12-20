#pragma once

#include "engine/math/vec.h"

namespace celeste::math {

struct Quat {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 1.0f;

  Quat() = default;
  Quat(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

  static Quat fromAxisAngle(const Vec3 &axis, float radians);

  Quat normalized() const;
  Quat conjugate() const;
  Vec3 rotate(const Vec3 &vector) const;

  Quat operator*(const Quat &other) const;

  static Quat interpolate(const Quat &from, const Quat &to, float alpha);
};

} // namespace celeste::math
