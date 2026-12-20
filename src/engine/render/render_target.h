#pragma once

#include "engine/render/color.h"
#include "engine/rhi/types.h"

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

enum class RenderTargetFormat {
  RGBA8,
  RGBA16F,
};

struct RenderTargetConfig {
  int width = 0;
  int height = 0;
  RenderTargetFormat format = RenderTargetFormat::RGBA8;
  bool depth = false;
  bool linear = false;
};

class RenderTarget {
private:
  rhi::RenderDevice *device = nullptr;
  rhi::RenderTargetHandle handle;
  rhi::TextureHandle colorTexture;
  rhi::SamplerHandle sampler;

  int width = 0;
  int height = 0;

public:
  RenderTarget() = default;
  ~RenderTarget() { this->destroy(); }

  RenderTarget(const RenderTarget &) = delete;
  RenderTarget &operator=(const RenderTarget &) = delete;

  bool create(rhi::RenderDevice &device, const RenderTargetConfig &config);
  void destroy();

  rhi::RenderTargetHandle getHandle() const { return this->handle; }
  rhi::TextureHandle getColorTextureHandle() const {
    return this->colorTexture;
  }
  rhi::SamplerHandle getSampler() const { return this->sampler; }

  int getWidth() const { return this->width; }
  int getHeight() const { return this->height; }
};

} // namespace celeste::render
