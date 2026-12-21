#pragma once

#include "engine/render/post_process.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/viewport.h"

namespace celeste::render {

struct RenderPresentation {
  ViewportConfig viewport;

  RenderPipelineType pipeline = RenderPipelineType::Forward3D;

  PostProcessConfig postProcess;
};

} // namespace celeste::render
