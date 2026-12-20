#include "game/render/mountain_camera.h"

#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float FOV_Y = 45.0f * 3.14159265f / 180.0f;
constexpr float NEAR_PLANE = 0.25f;
constexpr float FAR_PLANE = 50.0f;

constexpr float ORBIT_RADIUS = 15.0f;
constexpr float ORBIT_HEIGHT = 3.0f;
constexpr float ORBIT_ANGULAR_SPEED = 0.1f;
constexpr float POSITION_DAMPING_BASE = 0.1f;

const Vec3 LOOK_AT{0.0f, 7.0f, 0.0f};
const Vec3 TITLE_POSITION{0.0f, 12.0f, 24.0f};

} // namespace

MountainCamera::MountainCamera() {
  this->camera.setPosition(TITLE_POSITION);
  this->camera.setTarget(LOOK_AT);
  this->camera.setFovY(FOV_Y);
  this->camera.setPlanes(NEAR_PLANE, FAR_PLANE);
}

void MountainCamera::snapToTitle() {
  this->camera.setPosition(TITLE_POSITION);
  this->camera.setTarget(LOOK_AT);
  this->orbiting = false;
}

void MountainCamera::snapToMenu() {
  const Vec3 &position = this->camera.getPosition();
  this->orbitAngle = std::atan2(position.z, position.x);
  this->camera.setPosition({
      std::cos(this->orbitAngle) * ORBIT_RADIUS,
      ORBIT_HEIGHT,
      std::sin(this->orbitAngle) * ORBIT_RADIUS,
  });
  this->camera.setTarget(LOOK_AT);
  this->orbiting = true;
}

void MountainCamera::update(float dt) {
  if (!this->orbiting)
    return;

  this->orbitAngle -= ORBIT_ANGULAR_SPEED * dt;

  const Vec3 orbitPosition{
      std::cos(this->orbitAngle) * ORBIT_RADIUS,
      ORBIT_HEIGHT,
      std::sin(this->orbitAngle) * ORBIT_RADIUS,
  };

  const Vec3 &position = this->camera.getPosition();
  const float factor = 1.0f - std::pow(POSITION_DAMPING_BASE, dt);

  this->camera.setPosition(position + (orbitPosition - position) * factor);
  this->camera.setTarget(LOOK_AT);
}

RenderView MountainCamera::getView(float aspect) const {
  RenderView view;
  view.view = this->camera.getViewMatrix();
  view.projection = this->camera.getProjectionMatrix(aspect);
  view.position = this->camera.getPosition();
  return view;
}

} // namespace celeste::game
