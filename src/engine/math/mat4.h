#pragma once

#include "engine/math/quat.h"
#include "engine/math/vec.h"

namespace celeste::math {

struct Mat4 {
  float m[16] = {};

  static Mat4 identity();
  static Mat4 translate(const Vec3 &position);
  static Mat4 scale(const Vec3 &scale);
  static Mat4 rotate(const Quat &rotation);
  static Mat4 perspective(float fovY, float aspect, float nearPlane,
                          float farPlane);
  static Mat4 orthographic(float left, float right, float bottom, float top,
                           float nearPlane, float farPlane);
  static Mat4 lookAt(const Vec3 &eye, const Vec3 &target, const Vec3 &up);

  Mat4 operator*(const Mat4 &other) const;
  Vec3 transformPoint(const Vec3 &point) const;

  const float *data() const { return this->m; }
};

} // namespace celeste::math
