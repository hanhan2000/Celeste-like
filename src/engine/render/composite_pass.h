#pragma once

#include "engine/math/vec.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/shader.h"
#include "engine/rhi/types.h"

#include <string>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class RenderTarget;

class CompositePass : public RenderPass {
private:
  Shader shader;
  rhi::RenderDevice *device = nullptr;
  rhi::PipelineHandle pipeline;
  rhi::BufferHandle vertexBuffer;

  RenderTarget *scene3D = nullptr;
  RenderTarget &canvas2D;
  math::Vec3 background{0.004f, 0.005f, 0.008f};

public:
  CompositePass(RenderTarget *scene3D, RenderTarget &canvas2D,
                math::Vec3 background = {0.004f, 0.005f, 0.008f});
  ~CompositePass() override;

  CompositePass(const CompositePass &) = delete;
  CompositePass &operator=(const CompositePass &) = delete;

  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void execute(RenderContext &context) override;
};

} // namespace celeste::render
