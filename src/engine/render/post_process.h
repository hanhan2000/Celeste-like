#pragma once

namespace celeste::render {

struct PostProcessConfig {
  bool glowEnabled = false;
  float glowThreshold = 0.25f;
  float glowStrength = 0.45f;
};

} // namespace celeste::render
