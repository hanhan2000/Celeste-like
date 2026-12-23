#include "game/effect/strawberry_pulse.h"

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float STRAWBERRY_PULSE_DURATION = 0.6f;
constexpr float STRAWBERRY_PULSE_RADIUS_FROM = 4.0f;
constexpr float STRAWBERRY_PULSE_RADIUS_TO = 28.0f;

} // namespace

void StrawberryPulse::play(const Vec2 &position, float alpha) {
  this->bursts.add(position, STRAWBERRY_PULSE_DURATION,
                   STRAWBERRY_PULSE_RADIUS_FROM,
                   STRAWBERRY_PULSE_RADIUS_TO, alpha);
}

void StrawberryPulse::clear() { this->bursts.clear(); }

void StrawberryPulse::update(float dt) { this->bursts.update(dt); }

void StrawberryPulse::appendBursts(
    std::vector<ScreenDistortionBurst> &out) const {
  this->bursts.appendBursts(out);
}

} // namespace celeste::game
