#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/render_target.h"

#include <string>

namespace celeste::render {

class Renderer2D;
class Renderer3D;

class ForwardPipeline : public RenderPipeline {
private:
  Renderer2D &renderer2D;
  Renderer3D &renderer3D;
  std::string assetRoot;
  RenderTarget target3D;
  RenderTarget target2D;

public:
  ForwardPipeline(Renderer2D &renderer2D, Renderer3D &renderer3D,
                  std::string assetRoot);
  bool create(rhi::RenderDevice &device,
              const ViewportConfig &config) override;
  void execute(RenderContext &context) override;
};

} // namespace celeste::render
