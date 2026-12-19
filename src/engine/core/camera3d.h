#pragma once

#include "engine/core/camera.h"
#include "engine/math/mat4.h"
#include "engine/math/vec.h"

class Camera3D : public Camera {
private:
  Vec3 position{0.0f, 0.0f, 3.0f};
  Vec3 target{0.0f, 0.0f, 0.0f};
  Vec3 up{0.0f, 1.0f, 0.0f};

  float fovY = 60.0f * 3.14159265f / 180.0f;
  float nearPlane = 0.1f;
  float farPlane = 1000.0f;

public:
  void setPosition(const Vec3 &position) { this->position = position; }

  void setTarget(const Vec3 &target) { this->target = target; }

  void setUp(const Vec3 &up) { this->up = up; }

  void setFovY(float fovY) { this->fovY = fovY; }

  void setPlanes(float nearPlane, float farPlane) {
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
  }

  Mat4 getViewMatrix() const {
    return Mat4::lookAt(this->position, this->target, this->up);
  }

  Mat4 getProjectionMatrix(float aspect) const {
    return Mat4::perspective(this->fovY, aspect, this->nearPlane,
                             this->farPlane);
  }

  const Vec3 &getPosition() const { return this->position; }

  Vec3 getForward() const {
    return (this->target - this->position).normalized();
  }
};
