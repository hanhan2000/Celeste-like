#pragma once

#include "engine/render/render_presentation.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/types.h"
#include "engine/service/service.h"

#include <memory>
#include <optional>
#include <string>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::window {
class Window;
}

namespace celeste::render {

class RenderSpace;
class RenderPipeline;
struct RenderViews;

class RenderService : public service::Service {
private:
  std::unique_ptr<rhi::RenderDevice> device;
  std::unique_ptr<rhi::CommandList> commandList;
  rhi::SwapChainHandle swapChain;

  Renderer2D renderer2D;
  Renderer3D renderer3D;

  std::unique_ptr<Viewport> viewport;
  std::unique_ptr<RenderPipeline> activePipeline;

  std::optional<ScreenCanvasConfig> screenConfig;
  RenderTarget screenTarget;

  bool recording = false;

  std::string assetRoot;
  window::Window *window = nullptr;

  std::unique_ptr<RenderPipeline>
  createPipeline(const RenderPresentation &presentation);

public:
  explicit RenderService(std::string assetRoot);
  ~RenderService() override;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  bool setPresentation(const RenderPresentation &presentation);

  void render(RenderSpace &space, RenderSpace &screenSpace,
              RenderSpace *frameOverlaySpace, const RenderViews &views);
  void endFrame();

  rhi::RenderDevice &getDevice();
};

} // namespace celeste::render
