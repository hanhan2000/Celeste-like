#include "game/effect/displacement_bursts.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

void DisplacementBursts::add(const Vec2 &center, float duration,
                             float radiusFrom, float radiusTo,
                             float alphaFrom) {
  if (duration <= 0.0f)
    return;

  this->bursts.push_back(
      {center, 0.0f, duration, radiusFrom, radiusTo, alphaFrom});
}

void DisplacementBursts::update(float dt) {
  for (Burst &burst : this->bursts)
    burst.elapsed += dt;

  this->bursts.erase(
      std::remove_if(this->bursts.begin(), this->bursts.end(),
                     [](const Burst &burst) {
                       return burst.elapsed >= burst.duration;
                     }),
      this->bursts.end());
}

void DisplacementBursts::clear() { this->bursts.clear(); }

void DisplacementBursts::appendBursts(
    std::vector<ScreenDistortionBurst> &out) const {
  for (const Burst &burst : this->bursts) {
    const float progress =
        std::min(burst.elapsed / burst.duration, 1.0f);

    ScreenDistortionBurst result;
    result.center = burst.center;
    result.radius = burst.radiusFrom +
                    (burst.radiusTo - burst.radiusFrom) * progress;
    result.alpha = burst.alphaFrom * (1.0f - progress);
    out.push_back(result);
  }
}

} // namespace celeste::game
