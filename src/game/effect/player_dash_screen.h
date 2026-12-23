#pragma once

#include "engine/math/vec.h"
#include "engine/render/post_process.h"
#include "game/effect/player_dash_wave.h"

#include <vector>

namespace celeste::render {
class CameraShake;
}

namespace celeste::game {

class PlayerDashScreen {
private:
  render::CameraShake &shake;
  PlayerDashWave wave;

public:
  explicit PlayerDashScreen(render::CameraShake &shake);

  void onDash(const math::Vec2 &center, const math::Vec2 &direction);
  void clear();
  void update(float dt);

  void fillBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
