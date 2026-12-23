#include "game/effect/player_dash_screen.h"

#include "engine/render/camera_shake.h"

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float DASH_SHAKE_SECONDS = 0.2f;

} // namespace

PlayerDashScreen::PlayerDashScreen(CameraShake &shake) : shake(shake) {}

void PlayerDashScreen::onDash(const Vec2 &center, const Vec2 &direction) {
  this->shake.directionalShake(direction, DASH_SHAKE_SECONDS);
  this->wave.add(center);
}

void PlayerDashScreen::clear() { this->wave.clear(); }

void PlayerDashScreen::update(float dt) { this->wave.update(dt); }

void PlayerDashScreen::fillBursts(
    std::vector<ScreenDistortionBurst> &out) const {
  this->wave.fillBursts(out);
}

} // namespace celeste::game
