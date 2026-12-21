#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/shader.h"

#include <string>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class RenderTarget;

class GlowPass : public RenderPass {
private:
  RenderTarget &source;
  RenderTarget &target;
  float threshold = 0.0f;
  float strength = 0.0f;

  rhi::RenderDevice *device = nullptr;
  Shader shader;
  rhi::PipelineHandle pipeline;
  rhi::BufferHandle vertexBuffer;

  void destroy();

public:
  GlowPass(RenderTarget &source, RenderTarget &target, float threshold,
           float strength);
  ~GlowPass() override;

  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void execute(RenderContext &context) override;
};

} // namespace celeste::render
