#pragma once

#include "engine/render/fullscreen_effect_runner.h"
#include "engine/render/render_graph.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/view_renderer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
}

namespace celeste::render {

class RenderResourceManager;

class FrameRenderer {
private:
  rhi::RenderDevice *device = nullptr;
  std::string assetRoot;
  Renderer2D renderer2D;
  Renderer3D renderer3D;
  FullscreenEffectRunner fullscreenEffects;
  ViewRendererRegistry viewRenderers;
  RenderGraph graph;
  std::unique_ptr<RenderPipeline> defaultPipeline;
  std::unordered_map<std::uint32_t, std::unique_ptr<RenderPipeline>>
      pipelines;
  RenderPipeline *activePipeline = nullptr;

public:
  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void registerViewRenderer(ViewRendererId id, const std::string &name,
                            ViewRendererFactory factory);
  void registerRenderPipeline(RenderPipelineId id, const std::string &name,
                              RenderPipelineFactory factory);
  void setRenderPipeline(RenderPipelineId id);

  void renderFrame(const RenderFramePacket &frame,
                   rhi::CommandList &commandList,
                   const RenderTargetRef &output,
                   const RenderResourceManager &resources,
                   RenderTargetPool &targetPool, std::uint64_t frameSerial,
                   std::uint32_t frameSlot);
};

}
