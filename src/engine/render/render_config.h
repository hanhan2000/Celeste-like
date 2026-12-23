#pragma once

#include "engine/rhi/types.h"

namespace celeste::render {

struct RenderConfig {
  rhi::Backend backend = rhi::Backend::OpenGL;
  bool vsync = true;
};

} // namespace celeste::render
