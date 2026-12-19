#pragma once

#include "engine/asset/texture.h"
#include "engine/physics/vec.h"
#include "engine/render/color.h"

#include <vector>

struct ParticleType {
  enum class FadeMode { None, Late };
  enum class ColorMode { Static, Blink };

  std::vector<Subtexture> frames;

  Color color = Color::WHITE;
  Color color2 = Color::WHITE;
  ColorMode colorMode = ColorMode::Static;

  Vec2 acceleration;

  float directionRange = 0.0f;

  float speedMin = 0.0f;
  float speedMax = 0.0f;
  float speedMultiplier = 1.0f;

  float lifeMin = 0.0f;
  float lifeMax = 0.0f;

  float size = 1.0f;
  float sizeRange = 0.0f;

  bool scaleOut = false;

  FadeMode fadeMode = FadeMode::None;
};
