#include "engine/render/camera_shake.h"

#include <algorithm>
#include <cmath>

namespace celeste::render {

using namespace celeste::math;

void CameraShake::shake(float seconds) {
  this->directional = false;
  this->direction = {};
  this->timer = std::max(this->timer, seconds);
}

void CameraShake::directionalShake(const Vec2 &direction, float seconds) {
  if (direction.length() <= 0.0f) {
    this->shake(seconds);
    return;
  }

  this->directional = true;
  this->direction = direction.normalized();
  this->lastDirectionalShake = 0;
  this->timer = std::max(this->timer, seconds);
}

void CameraShake::stop() {
  this->timer = 0.0f;
  this->offset = {};
  this->sampleTimer = 0.0f;
}

void CameraShake::update(const core::FrameInfo &frame) {
  if (this->timer <= 0.0f) {
    this->offset = {};
    this->sampleTimer = 0.0f;
    return;
  }

  this->sampleTimer += frame.simulationDelta;
  if (this->sampleTimer >= CameraShake::SAMPLE_INTERVAL) {
    this->sampleTimer -= CameraShake::SAMPLE_INTERVAL;
    const int magnitude =
        static_cast<int>(std::ceil(this->timer * 10.0f));

    if (this->directional) {
      this->lastDirectionalShake =
          this->lastDirectionalShake == 0 ? 1 : -this->lastDirectionalShake;
      this->offset =
          this->direction *
          (-static_cast<float>(this->lastDirectionalShake * magnitude));
    } else {
      std::uniform_int_distribution<int> distribution(-magnitude, magnitude);
      this->offset = {
          static_cast<float>(distribution(this->random)),
          static_cast<float>(distribution(this->random)),
      };
    }
  }

  this->timer = std::max(0.0f, this->timer - frame.simulationDelta);
}

void CameraShake::apply(View2D &view, ViewZoom &) const {
  view.position += this->offset;
}

} // namespace celeste::render
