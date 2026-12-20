#include "texture.h"
#include "engine/asset/asset.h"
#include "engine/rhi/device.h"

namespace celeste::asset {

Texture::~Texture() {
  if (this->device == nullptr)
    return;

  if (this->sampler)
    this->device->destroySampler(this->sampler);
  if (this->handle)
    this->device->destroyTexture(this->handle);
}

bool Texture::create(rhi::RenderDevice &device, int width, int height,
                     const unsigned char *pixels) {
  if (width <= 0 || height <= 0 || pixels == nullptr)
    return false;

  if (this->device != nullptr) {
    if (this->sampler)
      this->device->destroySampler(this->sampler);
    if (this->handle)
      this->device->destroyTexture(this->handle);
  }

  this->device = &device;
  this->handle = {};
  this->sampler = {};
  this->width = 0;
  this->height = 0;
  this->repeat = false;
  this->linear = false;

  rhi::TextureDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = rhi::TextureFormat::RGBA8;
  this->handle = this->device->createTexture(desc, pixels);
  if (!this->handle)
    return false;

  this->width = width;
  this->height = height;
  this->rebuildSampler();
  return static_cast<bool>(this->sampler);
}

void Texture::rebuildSampler() {
  if (this->device == nullptr || !this->handle)
    return;

  if (this->sampler)
    this->device->destroySampler(this->sampler);

  rhi::SamplerDesc desc;
  desc.minFilter = this->linear ? rhi::Filter::Linear : rhi::Filter::Nearest;
  desc.magFilter = desc.minFilter;
  desc.wrapU = this->repeat ? rhi::WrapMode::Repeat : rhi::WrapMode::ClampToEdge;
  desc.wrapV = desc.wrapU;
  this->sampler = this->device->createSampler(desc);
}

void Texture::setWrap(bool repeat) {
  if (this->repeat == repeat)
    return;

  this->repeat = repeat;
  this->rebuildSampler();
}

void Texture::setLinear(bool linear) {
  if (this->linear == linear)
    return;

  this->linear = linear;
  this->rebuildSampler();
}

} // namespace celeste::asset
