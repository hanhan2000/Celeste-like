#pragma once

#include "engine/rhi/types.h"

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class ShadowMap {
private:
  rhi::RenderDevice *device = nullptr;
  rhi::RenderTargetHandle target;
  rhi::TextureHandle depthTexture;
  rhi::SamplerHandle sampler;
  int size = 0;

public:
  ShadowMap() = default;
  ~ShadowMap() { this->destroy(); }

  ShadowMap(const ShadowMap &) = delete;
  ShadowMap &operator=(const ShadowMap &) = delete;

  bool create(rhi::RenderDevice &device, int size);
  void destroy();

  rhi::RenderTargetHandle getTarget() const { return this->target; }
  rhi::TextureHandle getDepthTexture() const { return this->depthTexture; }
  rhi::SamplerHandle getSampler() const { return this->sampler; }
  int getSize() const { return this->size; }
};

} // namespace celeste::render
