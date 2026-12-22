#pragma once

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

// Celeste 的暗度合成：先收集光源生成 light map，再把暗度从 gameplay 场景里减掉。
class DarknessFeature final : public render::RenderFeature {
private:
  class LightPass;
  class ComposePass;

  rhi::RenderDevice *device = nullptr;
  render::Shader lightShader;
  render::Shader composeShader;
  rhi::PipelineHandle lightPipeline{};
  rhi::PipelineHandle composePipeline{};
  rhi::BufferHandle quadVertexBuffer{};

  void recordLightMap(rhi::CommandList &commandList,
                      const render::RenderTargetRef &target,
                      const render::ViewRaster &raster,
                      const LightingData &data) const;

  void recordCompose(rhi::CommandList &commandList,
                     const render::RenderTargetRef &scene,
                     const render::RenderTargetRef &lightMap,
                     const render::RenderTargetRef &target,
                     const LightingData &data) const;

public:
  ~DarknessFeature() override;

  bool create(render::RenderFeatureInit &init) override;
  void destroy() override;

  void addPasses(render::RenderFeatureContext &context) override;
};

}
