#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"

namespace celeste::core {

class Camera3D {
private:
  math::Vec3 position{0.0f, 0.0f, 3.0f};
  math::Vec3 target{0.0f, 0.0f, 0.0f};
  math::Vec3 up{0.0f, 1.0f, 0.0f};

  float fovY = 60.0f * 3.14159265f / 180.0f;
  float nearPlane = 0.1f;
  float farPlane = 1000.0f;

public:
  void setPosition(const math::Vec3 &position) { this->position = position; }

  void setTarget(const math::Vec3 &target) { this->target = target; }

  void setUp(const math::Vec3 &up) { this->up = up; }

  void setFovY(float fovY) { this->fovY = fovY; }

  void setPlanes(float nearPlane, float farPlane) {
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
  }

  math::Mat4 getViewMatrix() const {
    return math::Mat4::lookAt(this->position, this->target, this->up);
  }

  math::Mat4 getProjectionMatrix(float aspect) const {
    return math::Mat4::perspective(this->fovY, aspect, this->nearPlane,
                             this->farPlane);
  }

  const math::Vec3 &getPosition() const { return this->position; }

  const math::Vec3 &getTarget() const { return this->target; }

  math::Vec3 getForward() const {
    return (this->target - this->position).normalized();
  }
};

} // namespace celeste::core
