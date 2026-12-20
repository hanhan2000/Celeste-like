#include "render_target.h"

#include "engine/rhi/device.h"

namespace celeste::render {

bool RenderTarget::create(rhi::RenderDevice &device,
                          const RenderTargetConfig &config) {
  this->destroy();
  this->device = &device;

  rhi::RenderTargetDesc desc;
  desc.width = config.width;
  desc.height = config.height;
  desc.colorFormat = config.format == RenderTargetFormat::RGBA16F
                         ? rhi::TextureFormat::RGBA16F
                         : rhi::TextureFormat::RGBA8;
  desc.hasColor = true;
  desc.hasDepth = config.depth;
  desc.depthSampled = false;
  this->handle = device.createRenderTarget(desc);
  if (!this->handle) {
    this->device = nullptr;
    return false;
  }

  this->colorTexture = device.getRenderTargetColorTexture(this->handle);

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter =
      config.linear ? rhi::Filter::Linear : rhi::Filter::Nearest;
  samplerDesc.magFilter = samplerDesc.minFilter;
  samplerDesc.wrapU = rhi::WrapMode::ClampToEdge;
  samplerDesc.wrapV = rhi::WrapMode::ClampToEdge;
  this->sampler = device.createSampler(samplerDesc);
  if (!this->sampler) {
    device.destroyRenderTarget(this->handle);
    this->handle = {};
    this->colorTexture = {};
    this->device = nullptr;
    return false;
  }

  this->width = config.width;
  this->height = config.height;
  return true;
}

void RenderTarget::destroy() {
  if (this->device == nullptr)
    return;

  if (this->sampler)
    this->device->destroySampler(this->sampler);
  if (this->handle)
    this->device->destroyRenderTarget(this->handle);

  this->device = nullptr;
  this->handle = {};
  this->colorTexture = {};
  this->sampler = {};
  this->width = 0;
  this->height = 0;
}

} // namespace celeste::render
