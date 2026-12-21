#pragma once

#include "engine/render/blur_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/layer_composite_pass.h"
#include "engine/render/render_constants.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_graph.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/screen_distortion_pass.h"

#include <cstdint>
#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
}

namespace celeste::render {

class RenderResourceManager;

class FrameRenderer {
private:
  rhi::RenderDevice *device = nullptr;
  Renderer2D renderer2D;
  Renderer3D renderer3D;
  CompositePass compositePass;
  BlurPass blurPass;
  ScreenDistortionPass screenDistortionPass;
  LayerCompositePass layerCompositePass;
  RenderGraph graph;

public:
  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void renderFrame(const RenderFramePacket &frame,
                   rhi::CommandList &commandList,
                   const RenderTargetRef &output,
                   const RenderResourceManager &resources,
                   RenderTargetPool &targetPool, std::uint64_t frameSerial,
                   std::uint32_t frameSlot);
};

} // namespace celeste::render
