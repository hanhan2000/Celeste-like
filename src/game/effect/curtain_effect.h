#pragma once

#include "engine/effect/screen_effect.h"

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class CurtainEffect final : public effect::ScreenEffect {
private:
  static constexpr int LAYER = 1000;
  static constexpr float DURATION = 0.5f;

  float elapsed = 0.0f;
  bool wipeIn = false;
  bool finished = false;

public:
  explicit CurtainEffect(bool wipeIn);

  void update(double dt) override;

  bool isFinished() const { return this->finished; }

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
