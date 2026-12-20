#include "engine/core/camera_transition.h"

#include "engine/core/easing.h"

namespace celeste::core {

using namespace celeste::math;

void CameraTransition::start(const Vec2 &start, const Vec2 &target,
                             float duration) {
  this->targetPosition = target;
  this->tween.start(start, target, duration, Easing::cubicOut);
}

void CameraTransition::stop() { this->tween.stop(); }

void CameraTransition::update(float dt) { this->tween.update(dt); }

bool CameraTransition::isActive() const { return this->tween.isActive(); }

Vec2 CameraTransition::getPosition() const {
  if (this->tween.getProgress() > 0.9f)
    return this->targetPosition;

  return this->tween.getValue();
}

} // namespace celeste::core
