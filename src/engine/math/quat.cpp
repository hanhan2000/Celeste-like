#include "engine/math/quat.h"

#include <cmath>

namespace celeste::math {

Quat Quat::fromAxisAngle(const Vec3 &axis, float radians) {
  const Vec3 normalizedAxis = axis.normalized();
  const float halfAngle = radians * 0.5f;
  const float sine = std::sin(halfAngle);

  return {normalizedAxis.x * sine, normalizedAxis.y * sine,
          normalizedAxis.z * sine, std::cos(halfAngle)};
}

Quat Quat::normalized() const {
  const float length = std::sqrt(this->x * this->x + this->y * this->y +
                                 this->z * this->z + this->w * this->w);
  if (length <= 0.000001f)
    return Quat();

  return {this->x / length, this->y / length, this->z / length,
          this->w / length};
}

Quat Quat::conjugate() const { return {-this->x, -this->y, -this->z, this->w}; }

Vec3 Quat::rotate(const Vec3 &vector) const {
  const Quat q = this->normalized();
  const Vec3 qVector{q.x, q.y, q.z};
  const Vec3 t = Vec3::cross(qVector, vector) * 2.0f;
  return vector + t * q.w + Vec3::cross(qVector, t);
}

Quat Quat::operator*(const Quat &other) const {
  return {this->w * other.x + this->x * other.w + this->y * other.z -
              this->z * other.y,
          this->w * other.y - this->x * other.z + this->y * other.w +
              this->z * other.x,
          this->w * other.z + this->x * other.y - this->y * other.x +
              this->z * other.w,
          this->w * other.w - this->x * other.x - this->y * other.y -
              this->z * other.z};
}

Quat Quat::interpolate(const Quat &from, const Quat &to, float alpha) {
  Quat a = from.normalized();
  Quat b = to.normalized();
  const float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (dot < 0.0f)
    b = {-b.x, -b.y, -b.z, -b.w};

  return Quat(a.x + (b.x - a.x) * alpha, a.y + (b.y - a.y) * alpha,
              a.z + (b.z - a.z) * alpha, a.w + (b.w - a.w) * alpha)
      .normalized();
}

} // namespace celeste::math
