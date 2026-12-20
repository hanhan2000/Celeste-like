#include "engine/math/mat4.h"

#include <cmath>

namespace celeste::math {

Mat4 Mat4::identity() {
  Mat4 result;
  result.m[0] = 1.0f;
  result.m[5] = 1.0f;
  result.m[10] = 1.0f;
  result.m[15] = 1.0f;
  return result;
}

Mat4 Mat4::translate(const Vec3 &position) {
  Mat4 result = Mat4::identity();
  result.m[12] = position.x;
  result.m[13] = position.y;
  result.m[14] = position.z;
  return result;
}

Mat4 Mat4::scale(const Vec3 &scale) {
  Mat4 result = Mat4::identity();
  result.m[0] = scale.x;
  result.m[5] = scale.y;
  result.m[10] = scale.z;
  return result;
}

Mat4 Mat4::rotate(const Quat &rotation) {
  const Quat q = rotation.normalized();
  const float xx = q.x * q.x;
  const float yy = q.y * q.y;
  const float zz = q.z * q.z;
  const float xy = q.x * q.y;
  const float xz = q.x * q.z;
  const float yz = q.y * q.z;
  const float wx = q.w * q.x;
  const float wy = q.w * q.y;
  const float wz = q.w * q.z;

  Mat4 result = Mat4::identity();
  result.m[0] = 1.0f - 2.0f * (yy + zz);
  result.m[4] = 2.0f * (xy - wz);
  result.m[8] = 2.0f * (xz + wy);

  result.m[1] = 2.0f * (xy + wz);
  result.m[5] = 1.0f - 2.0f * (xx + zz);
  result.m[9] = 2.0f * (yz - wx);

  result.m[2] = 2.0f * (xz - wy);
  result.m[6] = 2.0f * (yz + wx);
  result.m[10] = 1.0f - 2.0f * (xx + yy);
  return result;
}

Mat4 Mat4::perspective(float fovY, float aspect, float nearPlane,
                       float farPlane) {
  Mat4 result;
  const float f = 1.0f / std::tan(fovY * 0.5f);
  const float range = nearPlane - farPlane;

  result.m[0] = f / aspect;
  result.m[5] = f;
  result.m[10] = (farPlane + nearPlane) / range;
  result.m[11] = -1.0f;
  result.m[14] = (2.0f * farPlane * nearPlane) / range;
  return result;
}

Mat4 Mat4::orthographic(float left, float right, float bottom, float top,
                        float nearPlane, float farPlane) {
  Mat4 result = Mat4::identity();
  result.m[0] = 2.0f / (right - left);
  result.m[5] = 2.0f / (top - bottom);
  result.m[10] = -2.0f / (farPlane - nearPlane);
  result.m[12] = -(right + left) / (right - left);
  result.m[13] = -(top + bottom) / (top - bottom);
  result.m[14] = -(farPlane + nearPlane) / (farPlane - nearPlane);
  return result;
}

Mat4 Mat4::lookAt(const Vec3 &eye, const Vec3 &target, const Vec3 &up) {
  const Vec3 forward = (target - eye).normalized();
  const Vec3 side = Vec3::cross(forward, up).normalized();
  const Vec3 realUp = Vec3::cross(side, forward);

  Mat4 result = Mat4::identity();
  result.m[0] = side.x;
  result.m[1] = realUp.x;
  result.m[2] = -forward.x;

  result.m[4] = side.y;
  result.m[5] = realUp.y;
  result.m[6] = -forward.y;

  result.m[8] = side.z;
  result.m[9] = realUp.z;
  result.m[10] = -forward.z;

  result.m[12] = -Vec3::dot(side, eye);
  result.m[13] = -Vec3::dot(realUp, eye);
  result.m[14] = Vec3::dot(forward, eye);
  return result;
}

Mat4 Mat4::operator*(const Mat4 &other) const {
  Mat4 result;
  for (int column = 0; column < 4; column++) {
    for (int row = 0; row < 4; row++) {
      float value = 0.0f;
      for (int k = 0; k < 4; k++)
        value += this->m[k * 4 + row] * other.m[column * 4 + k];

      result.m[column * 4 + row] = value;
    }
  }

  return result;
}

Vec3 Mat4::transformPoint(const Vec3 &point) const {
  return {this->m[0] * point.x + this->m[4] * point.y + this->m[8] * point.z +
              this->m[12],
          this->m[1] * point.x + this->m[5] * point.y + this->m[9] * point.z +
              this->m[13],
          this->m[2] * point.x + this->m[6] * point.y + this->m[10] * point.z +
              this->m[14]};
}

} // namespace celeste::math
