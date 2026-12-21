#pragma once

#include "engine/render/render_target.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

// RenderThread 所有。目标必须 release 并等到 retireFrame 后才能再次 acquire。
class RenderTargetPool {
private:
  struct Entry {
    RenderTargetConfig config;
    std::unique_ptr<RenderTarget> target;
    bool available = true;
    std::uint64_t releasedFrame = 0;
  };

  rhi::RenderDevice *device = nullptr;
  std::vector<Entry> entries;
  std::uint64_t retiredFrame = 0;

public:
  RenderTargetPool() = default;
  ~RenderTargetPool() { this->shutdown(); }

  RenderTargetPool(const RenderTargetPool &) = delete;
  RenderTargetPool &operator=(const RenderTargetPool &) = delete;

  void initialize(rhi::RenderDevice &device);
  void shutdown();

  RenderTarget *acquire(const RenderTargetConfig &config,
                        std::uint64_t frameSerial);
  void release(RenderTarget *target, std::uint64_t frameSerial);
  void retireFrame(std::uint64_t frameSerial);
};

} // namespace celeste::render
