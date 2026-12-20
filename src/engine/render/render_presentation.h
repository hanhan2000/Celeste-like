#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/viewport.h"

namespace celeste::render {

struct RenderPresentation {
  ViewportConfig viewport;

  RenderPipelineType pipeline = RenderPipelineType::Forward3D;
};

} // namespace celeste::render
