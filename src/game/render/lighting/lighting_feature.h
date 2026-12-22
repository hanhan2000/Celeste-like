#pragma once

#include "engine/render/blur_pass.h"
#include "engine/render/render_feature.h"
#include "engine/render/render_target.h"
#include "engine/render/shader.h"
#include "engine/render/view_raster.h"
#include "engine/rhi/types.h"

namespace celeste::rhi {
class CommandList;
class RenderDevice;
}

namespace celeste::game {

class LightingData;

// Celeste 的光照合成：先收集光源和自发光生成 light map，再合成进 gameplay 场景。
// BloomPoint 不做直接加色，而是作为 mask 叠加经过高斯模糊的屏幕颜色。
class LightingFeature final : public render::RenderFeature {
private:
  class LightPass;
  class ComposePass;
  class BlurScenePass;
  class BloomMaskPass;
  class BloomComposePass;

  rhi::RenderDevice *device = nullptr;
  render::BlurPass blurPass;
  render::Shader lightShader;
  render::Shader composeShader;
  render::Shader bloomMaskShader;
  render::Shader bloomComposeShader;
  rhi::PipelineHandle lightPipeline{};
  rhi::PipelineHandle composePipeline{};
  rhi::PipelineHandle bloomMaskPipeline{};
  rhi::PipelineHandle bloomComposePipeline{};
  rhi::BufferHandle quadVertexBuffer{};
  rhi::TextureHandle bloomGradientTexture{};
  rhi::SamplerHandle bloomGradientSampler{};

  void recordLightMap(rhi::CommandList &commandList,
                      const render::RenderTargetRef &target,
                      const render::ViewRaster &raster,
                      const LightingData &data) const;

  void recordCompose(rhi::CommandList &commandList,
                     const render::RenderTargetRef &scene,
                     const render::RenderTargetRef &lightMap,
                     const render::RenderTargetRef &target,
                     const LightingData &data) const;

  void recordBloomMask(rhi::CommandList &commandList,
                       const render::RenderTargetRef &target,
                       const render::ViewRaster &raster,
                       const LightingData &data) const;

  void recordBloomCompose(rhi::CommandList &commandList,
                          const render::RenderTargetRef &scene,
                          const render::RenderTargetRef &blurred,
                          const render::RenderTargetRef &mask,
                          const render::RenderTargetRef &target) const;

public:
  ~LightingFeature() override;

  bool create(render::RenderFeatureInit &init) override;
  void destroy() override;

  void addPasses(render::RenderFeatureContext &context) override;
};

}
