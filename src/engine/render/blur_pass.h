#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/shader.h"

#include <string>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class RenderTarget;

class BlurPass : public RenderPass {
private:
  RenderTarget &source;
  RenderTarget &horizontal;
  RenderTarget &vertical;

  rhi::RenderDevice *device = nullptr;
  Shader shader;
  rhi::PipelineHandle pipeline;
  rhi::BufferHandle vertexBuffer;

  void destroy();

public:
  BlurPass(RenderTarget &source, RenderTarget &horizontal,
           RenderTarget &vertical);
  ~BlurPass() override;

  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void execute(RenderContext &context) override;
};

} // namespace celeste::render
