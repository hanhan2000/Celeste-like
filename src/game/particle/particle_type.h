#pragma once

#include "engine/render/texture.h"
#include "engine/math/vec.h"
#include "engine/render/color.h"

#include <vector>

namespace celeste::game {

struct ParticleType {
  enum class FadeMode { None, Late };
  enum class ColorMode { Static, Blink };
  enum class RotationMode { None, Random };

  std::vector<render::Subtexture> frames;

  render::Color color = render::Color::WHITE;
  render::Color color2 = render::Color::WHITE;
  ColorMode colorMode = ColorMode::Static;

  math::Vec2 acceleration;

  float directionRange = 0.0f;

  float speedMin = 0.0f;
  float speedMax = 0.0f;
  float speedMultiplier = 1.0f;

  float lifeMin = 0.0f;
  float lifeMax = 0.0f;

  float size = 1.0f;
  float sizeRange = 0.0f;

  float spinMin = 0.0f;
  float spinMax = 0.0f;
  bool spinFlippedChance = false;

  bool scaleOut = false;

  FadeMode fadeMode = FadeMode::None;

  RotationMode rotationMode = RotationMode::None;
};

} // namespace celeste::game
