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
  switch (config.format) {
  case RenderTargetFormat::RGBA8:
    desc.colorFormat = rhi::TextureFormat::RGBA8;
    break;
  case RenderTargetFormat::RGBA16F:
    desc.colorFormat = rhi::TextureFormat::RGBA16F;
    break;
  case RenderTargetFormat::Depth24:
    desc.colorFormat = rhi::TextureFormat::RGBA8;
    break;
  }
  desc.hasColor = config.color;
  desc.hasDepth = config.depth;
  desc.depthSampled = config.depthSampled;

  this->handle = device.createRenderTarget(desc);
  if (!this->handle) {
    this->device = nullptr;
    return false;
  }

  if (config.color)
    this->colorTexture = device.getRenderTargetColorTexture(this->handle);
  if (config.depth)
    this->depthTexture = device.getRenderTargetDepthTexture(this->handle);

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
    this->depthTexture = {};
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
  this->depthTexture = {};
  this->sampler = {};
  this->width = 0;
  this->height = 0;
}

RenderTargetRef getRenderTargetRef(rhi::RenderDevice &device,
                                   rhi::RenderTargetHandle handle) {
  return RenderTargetRef{
      .handle = handle,
      .colorTexture = device.getRenderTargetColorTexture(handle),
      .depthTexture = device.getRenderTargetDepthTexture(handle),
      .sampler = {},
      .width = device.getRenderTargetWidth(handle),
      .height = device.getRenderTargetHeight(handle),
  };
}

} // namespace celeste::render
