#include "engine/render/texture.h"

#include "engine/render/render_resource_api.h"

#include <utility>

namespace celeste::render {

namespace {

rhi::SamplerDesc makeSampler(bool repeat, bool linear) {
  rhi::SamplerDesc desc;
  desc.minFilter = linear ? rhi::Filter::Linear : rhi::Filter::Nearest;
  desc.magFilter = desc.minFilter;
  desc.wrapU = repeat ? rhi::WrapMode::Repeat : rhi::WrapMode::ClampToEdge;
  desc.wrapV = desc.wrapU;
  return desc;
}

} // namespace

Texture::~Texture() {
  if (this->resources == nullptr || !this->resourceId)
    return;

  this->resources->releaseTexture(this->resourceId);
}

bool Texture::create(render::RenderResourceApi &resources, int width,
                     int height, const unsigned char *pixels) {
  if (width <= 0 || height <= 0 || pixels == nullptr)
    return false;

  if (this->resources != nullptr && this->resourceId)
    this->resources->releaseTexture(this->resourceId);

  render::TextureUpload upload;
  upload.width = width;
  upload.height = height;
  upload.format = rhi::TextureFormat::RGBA8;
  upload.pixels.assign(pixels, pixels + width * height * 4);

  this->resources = &resources;
  this->resourceId = resources.createTexture(
      std::move(upload), makeSampler(this->repeat, this->linear));
  if (!this->resourceId)
    return false;

  this->width = width;
  this->height = height;
  return true;
}

void Texture::updateSampler() {
  if (this->resources == nullptr || !this->resourceId)
    return;

  this->resources->updateTextureSampler(
      this->resourceId, makeSampler(this->repeat, this->linear));
}

void Texture::setWrap(bool repeat) {
  if (this->repeat == repeat)
    return;

  this->repeat = repeat;
  this->updateSampler();
}

void Texture::setLinear(bool linear) {
  if (this->linear == linear)
    return;

  this->linear = linear;
  this->updateSampler();
}

} // namespace celeste::render
