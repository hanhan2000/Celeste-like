#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/render_target.h"

#include <string>

namespace celeste::render {

class Renderer2D;

class Canvas2DPipeline : public RenderPipeline {
private:
  Renderer2D &renderer2D;
  std::string assetRoot;
  RenderTarget target2D;

public:
  Canvas2DPipeline(Renderer2D &renderer2D, std::string assetRoot);
  bool create(rhi::RenderDevice &device,
              const ViewportConfig &config) override;
  void execute(RenderContext &context) override;
};

} // namespace celeste::render
