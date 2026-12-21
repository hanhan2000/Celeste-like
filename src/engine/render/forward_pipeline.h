#pragma once

#include "engine/render/post_process.h"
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
  PostProcessConfig postProcess;
  RenderTarget target3D;
  RenderTarget target2D;
  RenderTarget blurA;
  RenderTarget blurB;

public:
  ForwardPipeline(Renderer2D &renderer2D, Renderer3D &renderer3D,
                  std::string assetRoot, PostProcessConfig postProcess = {});
  bool create(rhi::RenderDevice &device, const ViewportConfig &config) override;
  void execute(RenderContext &context) override;
};

} // namespace celeste::render
