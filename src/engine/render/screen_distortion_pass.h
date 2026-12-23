#pragma once

#include "engine/render/post_process.h"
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

class DescriptorSetArena;

// 屏幕位移扭曲：先按 burst 生成位移贴图，再用它重新采样层颜色。
class ScreenDistortionPass {
private:
  static constexpr std::size_t MAX_BURSTS = 64;

  struct BurstVertex {
    float x, y;
    float u, v;
    float r, g, b, a;
  };

  rhi::RenderDevice *device = nullptr;

  Shader displacementShader;
  Shader distortShader;

  rhi::PipelineHandle displacementPipeline;
  rhi::PipelineHandle distortPipeline;

  rhi::BufferHandle burstVertexBuffer;
  rhi::BufferHandle fullscreenQuad;

  rhi::TextureHandle circleTexture;
  rhi::SamplerHandle circleSampler;

public:
  ScreenDistortionPass() = default;
  ~ScreenDistortionPass() { this->destroy(); }

  ScreenDistortionPass(const ScreenDistortionPass &) = delete;
  ScreenDistortionPass &operator=(const ScreenDistortionPass &) = delete;

  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void recordDisplacement(rhi::CommandList &commandList,
                          DescriptorSetArena &descriptorSets,
                          const RenderTargetRef &target,
                          const View2D &rasterView,
                          const math::Vec2 &pixelSize,
                          const std::vector<ScreenDistortionBurst> &bursts) const;

  void recordDistort(rhi::CommandList &commandList,
                     DescriptorSetArena &descriptorSets,
                     const RenderTargetRef &scene,
                     const RenderTargetRef &displacement,
                     const RenderTargetRef &target) const;
};

} // namespace celeste::render
