#pragma once

#include "engine/render/light2d.h"
#include "engine/render/render_target.h"
#include "engine/render/render_view.h"
#include "engine/render/shader.h"
#include "engine/rhi/types.h"

#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
}

namespace celeste::render {

class Light2DPass {
private:
  static constexpr int MAX_SHADOW_VERTICES = 2048 * 6;

  rhi::RenderDevice *device = nullptr;

  Shader lightColorShader;
  Shader lightShadowShader;
  Shader lightBlendShader;
  Shader softBlendShader;
  Shader ambientShader;
  Shader resolveShader;

  rhi::PipelineHandle lightColorPipeline;
  rhi::PipelineHandle lightShadowPipeline;
  rhi::PipelineHandle lightBlendPipeline;
  rhi::PipelineHandle softBlendPipeline;
  rhi::PipelineHandle ambientPipeline;
  rhi::PipelineHandle resolvePipeline;

  rhi::BufferHandle quadVertexBuffer;
  rhi::BufferHandle shadowVertexBuffer;

public:
  Light2DPass() = default;
  ~Light2DPass() { this->destroy(); }

  Light2DPass(const Light2DPass &) = delete;
  Light2DPass &operator=(const Light2DPass &) = delete;

  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void recordAmbient(rhi::CommandList &commandList,
                     const RenderTargetRef &scene,
                     const RenderTargetRef &target, float darkness) const;

  void recordLightColor(rhi::CommandList &commandList,
                        const RenderTargetRef &target,
                        const View2D &rasterView,
                        const math::Vec2 &pixelSize,
                        const PointLight2DData &light) const;

  void recordLightShadow(rhi::CommandList &commandList,
                         const RenderTargetRef &target,
                         const View2D &rasterView,
                         const math::Vec2 &pixelSize,
                         const PointLight2DData &light,
                         const std::vector<LightOccluderEdge> &occluders) const;

  void recordLightBlend(rhi::CommandList &commandList,
                        const RenderTargetRef &scene,
                        const RenderTargetRef &lightColor,
                        const RenderTargetRef &lightShadow,
                        const RenderTargetRef &target,
                        const PointLight2DData &light) const;

  void recordResolve(rhi::CommandList &commandList,
                     const RenderTargetRef &source,
                     const RenderTargetRef &target) const;
};

}
