#pragma once

#include "engine/render/color.h"

namespace celeste::game {

class PlayerFlash {
private:
  static constexpr float INTERVAL = .05f;
  static constexpr render::Color TIRED_COLOR{1.0f, 0.0f, 0.0f, 1.0f};

  float timer = 0.0f;
  bool visible = false;

public:
  void update(float dt);

  render::Color getColor(bool tired) const;
};

} // namespace celeste::game
