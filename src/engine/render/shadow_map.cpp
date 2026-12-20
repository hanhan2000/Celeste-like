#include "engine/render/shadow_map.h"

#include "engine/rhi/device.h"

#include <cstdio>

namespace celeste::render {

bool ShadowMap::create(rhi::RenderDevice &device, int size) {
  this->destroy();
  this->device = &device;

  rhi::RenderTargetDesc desc;
  desc.width = size;
  desc.height = size;
  desc.hasColor = false;
  desc.hasDepth = true;
  desc.depthSampled = true;
  this->target = device.createRenderTarget(desc);
  if (!this->target) {
    this->device = nullptr;
    return false;
  }

  this->depthTexture = device.getRenderTargetDepthTexture(this->target);

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter = rhi::Filter::Nearest;
  samplerDesc.magFilter = rhi::Filter::Nearest;
  samplerDesc.wrapU = rhi::WrapMode::ClampToBorder;
  samplerDesc.wrapV = rhi::WrapMode::ClampToBorder;
  samplerDesc.borderWhite = true;
  this->sampler = device.createSampler(samplerDesc);
  if (!this->sampler) {
    device.destroyRenderTarget(this->target);
    this->target = {};
    this->depthTexture = {};
    this->device = nullptr;
    return false;
  }

  this->size = size;
  return true;
}

void ShadowMap::destroy() {
  if (this->device == nullptr)
    return;

  if (this->sampler)
    this->device->destroySampler(this->sampler);
  if (this->target)
    this->device->destroyRenderTarget(this->target);

  this->device = nullptr;
  this->target = {};
  this->depthTexture = {};
  this->sampler = {};
  this->size = 0;
}

} // namespace celeste::render
