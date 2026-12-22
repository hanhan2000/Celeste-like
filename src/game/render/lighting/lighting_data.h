#pragma once

#include "engine/render/render_extension.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"

#include <vector>

namespace celeste::game {

struct LightingData final : render::RenderExtensionData {
  float darkness = 0.0f;
  std::vector<LightSource> lights;
  std::vector<BloomSource> blooms;
};

}
