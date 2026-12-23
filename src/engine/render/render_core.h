#pragma once

#include "engine/render/frame_renderer.h"
#include "engine/render/render_command.h"
#include "engine/render/render_config.h"
#include "engine/render/render_constants.h"
#include "engine/render/render_resource_manager.h"
#include "engine/render/render_target_pool.h"
#include "engine/rhi/types.h"

#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
}

namespace celeste::window {
class Window;
}

namespace celeste::render {

class RenderCore {
private:
  struct FrameSlot {
    std::unique_ptr<rhi::CommandList> commandList;
    rhi::FenceHandle fence;
  };

  struct InFlightFrame {
    std::uint64_t serial = 0;
    std::uint32_t slot = 0;
  };

  struct DeferredDelete {
    std::uint64_t retireAfterSerial = 0;
    std::function<void(RenderCore &)> execute;
  };

  rhi::RenderDevice *device = nullptr;
  rhi::SwapChainHandle swapChain;
  std::array<FrameSlot, MAX_FRAMES_IN_FLIGHT> frameSlots{};
  std::uint32_t swapChainWidth = 0;
  std::uint32_t swapChainHeight = 0;

  RenderResourceManager resources;
  RenderTargetPool targetPool;
  FrameRenderer frameRenderer;

  std::deque<InFlightFrame> inFlight;
  std::vector<DeferredDelete> deferredDeletes;

  std::uint64_t nextFrameSerial = 1;
  std::uint64_t lastSubmittedSerial = 0;

  void retireFrame(std::uint64_t serial);
  void retireCompletedFrames(bool waitAll);
  void waitOldestFrame();
  void runDeferredDeletes(std::uint64_t completedSerial);
  void deferDelete(std::function<void(RenderCore &)> execute);
  void destroyDeviceResources();

public:
  RenderCore() = default;
  ~RenderCore() { this->shutdown(); }

  RenderCore(const RenderCore &) = delete;
  RenderCore &operator=(const RenderCore &) = delete;

  bool initialize(window::Window &window, const RenderConfig &renderConfig,
                  const std::string &assetRoot, int width, int height);
  void shutdown();

  void applyResourceCommand(RenderCommand &command);
  void renderFrame(RenderFramePacket packet);
  void resizeSwapChain(int width, int height);
  void waitIdle();
};

} // namespace celeste::render
