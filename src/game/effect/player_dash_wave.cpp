#include "game/effect/player_dash_wave.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

void PlayerDashWave::add(const Vec2 &center) {
  this->bursts.push_back({center, 0.0f});
}

void PlayerDashWave::update(float dt) {
  for (Burst &burst : this->bursts)
    burst.elapsed += dt;

  this->bursts.erase(
      std::remove_if(this->bursts.begin(), this->bursts.end(),
                     [](const Burst &burst) {
                       return burst.elapsed >= PlayerDashWave::DURATION;
                     }),
      this->bursts.end());
}

void PlayerDashWave::clear() { this->bursts.clear(); }

void PlayerDashWave::fillBursts(std::vector<ScreenDistortionBurst> &out) const {
  out.clear();
  out.reserve(this->bursts.size());

  for (const Burst &burst : this->bursts) {
    const float progress =
        std::min(burst.elapsed / PlayerDashWave::DURATION, 1.0f);
    const float inverse = 1.0f - progress;
    const float eased = 1.0f - inverse * inverse;

    ScreenDistortionBurst result;
    result.center = burst.center;
    result.radius =
        PlayerDashWave::RADIUS_FROM +
        (PlayerDashWave::RADIUS_TO - PlayerDashWave::RADIUS_FROM) * eased;
    result.alpha =
        PlayerDashWave::ALPHA_FROM +
        (PlayerDashWave::ALPHA_TO - PlayerDashWave::ALPHA_FROM) * eased;
    out.push_back(result);
  }
}

} // namespace celeste::game
