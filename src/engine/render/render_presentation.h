#pragma once

#include "engine/render/post_process.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/viewport.h"

#include <optional>

namespace celeste::render {

struct ScreenCanvasConfig {
  int width = 1920;
  int height = 1080;
  bool pixelSnap = true;
  ViewportConfig::Filter filter = ViewportConfig::Filter::LINEAR;
};

struct RenderPresentation {
  ViewportConfig world;

  std::optional<ScreenCanvasConfig> screen;

  RenderPipelineType pipeline = RenderPipelineType::Forward3D;

  PostProcessConfig postProcess;
};

} // namespace celeste::render
