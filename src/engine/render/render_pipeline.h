#pragma once

#include "engine/render/render_extension.h"
#include "engine/render/render_graph.h"
#include "engine/render/view_raster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class FullscreenEffectRunner;
class Renderer2D;
class Renderer3D;
class RenderResourceManager;
class ViewRendererRegistry;
struct RenderFramePacket;

struct RenderPipelineInit {
  rhi::RenderDevice &device;
  const std::string &assetRoot;
  Renderer2D &renderer2D;
  Renderer3D &renderer3D;
  FullscreenEffectRunner &fullscreenEffects;
  ViewRendererRegistry &viewRenderers;
};

struct RenderPipelineContext {
  RenderGraph &graph;
  RenderGraph::TextureHandle output;
  int outputWidth = 0;
  int outputHeight = 0;
  const RenderFramePacket &frame;
  const RenderResourceManager &resourceManager;
  Renderer2D &renderer2D;
  Renderer3D &renderer3D;
  FullscreenEffectRunner &fullscreenEffects;
  ViewRendererRegistry &viewRenderers;
  std::uint64_t frameSerial = 0;
  std::uint32_t frameSlot = 0;
};

// 最终输出栈中的一层。所有层的颜色目标都按预乘 alpha 累积。
struct PresentLayer {
  RenderGraph::TextureHandle color;
  int targetWidth = 0;
  int targetHeight = 0;
  ViewPresent present;
};

class RenderPipeline {
public:
  virtual ~RenderPipeline() = default;

  virtual bool create(RenderPipelineInit &) { return true; }
  virtual void destroy() {}

  virtual void renderFrame(RenderPipelineContext &context) = 0;
};

using RenderPipelineFactory =
    std::function<std::unique_ptr<RenderPipeline>()>;

}
