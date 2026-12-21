#include "engine/render/render_target_pool.h"

#include "engine/rhi/device.h"

namespace celeste::render {

void RenderTargetPool::initialize(rhi::RenderDevice &device) {
  this->shutdown();
  this->device = &device;
}

void RenderTargetPool::shutdown() {
  this->entries.clear();
  this->device = nullptr;
  this->retiredFrame = 0;
}

RenderTarget *RenderTargetPool::acquire(const RenderTargetConfig &config,
                                        std::uint64_t frameSerial) {
  if (this->device == nullptr)
    return nullptr;

  for (Entry &entry : this->entries) {
    if (entry.available && entry.releasedFrame <= this->retiredFrame &&
        entry.config == config) {
      entry.available = false;
      return entry.target.get();
    }
  }

  auto target = std::make_unique<RenderTarget>();
  if (!target->create(*this->device, config))
    return nullptr;

  RenderTarget *raw = target.get();
  this->entries.push_back(Entry{
      .config = config,
      .target = std::move(target),
      .available = false,
      .releasedFrame = frameSerial,
  });
  return raw;
}

void RenderTargetPool::release(RenderTarget *target,
                               std::uint64_t frameSerial) {
  if (target == nullptr)
    return;

  for (Entry &entry : this->entries) {
    if (entry.target.get() != target)
      continue;

    entry.available = true;
    entry.releasedFrame = frameSerial;
    return;
  }
}

void RenderTargetPool::retireFrame(std::uint64_t frameSerial) {
  if (frameSerial > this->retiredFrame)
    this->retiredFrame = frameSerial;
}

} // namespace celeste::render
