#pragma once

#include "game/effect/displacement_bursts.h"

#include <vector>

namespace celeste::game {

class StrawberryPulse {
private:
  DisplacementBursts bursts;

public:
  void play(const math::Vec2 &position, float alpha);
  void clear();
  void update(float dt);

  void appendBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
