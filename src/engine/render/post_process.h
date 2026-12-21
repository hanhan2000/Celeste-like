#pragma once

#include "engine/math/vec.h"

#include <vector>

namespace celeste::render {

struct ScreenDistortionBurst {
  math::Vec2 center{};
  float radius = 0.0f;
  float alpha = 0.0f;
};

struct PostProcessConfig {
  bool glowEnabled = false;
  float glowThreshold = 0.25f;
  float glowStrength = 0.45f;

  // 屏幕位移扭曲：已有 burst 时由引擎生成本层位移贴图并扭曲本层颜色。
  std::vector<ScreenDistortionBurst> distortionBursts;
};

} // namespace celeste::render
