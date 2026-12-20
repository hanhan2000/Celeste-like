#include "engine/render/material.h"

#include "engine/asset/asset.h"
#include "engine/render/material_desc.h"
#include "engine/render/mesh_data.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <cstdint>

namespace celeste::render {

using namespace celeste::asset;

namespace {

struct MaterialUniforms {
  float baseColor[4];
  int32_t flags[4];
};

ShaderLayout materialShaderLayout() {
  ShaderLayout layout;
  layout.uniformBuffers = {{"Frame", 1}, {"Material", 2}};
  layout.textures = {{"uBaseColorTexture", 0}, {"uShadowMap", 1}};
  layout.pushConstantSize = 128;
  return layout;
}

rhi::CullMode toRHICullMode(CullMode cull) {
  if (cull == CullMode::None)
    return rhi::CullMode::None;
  if (cull == CullMode::Front)
    return rhi::CullMode::Front;
  return rhi::CullMode::Back;
}

} // namespace

Material::~Material() {
  if (this->device == nullptr)
    return;

  if (this->pipeline)
    this->device->destroyPipeline(this->pipeline);
  if (this->materialUniforms)
    this->device->destroyBuffer(this->materialUniforms);
  if (this->sampler)
    this->device->destroySampler(this->sampler);
  this->shader.destroy();
  this->device = nullptr;
}

bool Material::create(asset::AssetManager &assetManager,
                      const MaterialDesc &desc) {
  this->device = &assetManager.getDevice();
  if (!this->shader.load(*this->device, assetManager.getPath(desc.vertexPath),
                         assetManager.getPath(desc.fragmentPath),
                         materialShaderLayout()))
    return false;

  this->baseColor = desc.baseColor;
  this->flipTextureV = desc.flipTextureV;
  this->textureSRGB = desc.textureSRGB;
  this->linearFilter = desc.linearFilter;
  this->repeatTexture = desc.repeatTexture;
  this->state = desc.renderState;

  if (!desc.texturePath.empty())
    this->baseColorTexture = assetManager.acquire<Texture>(desc.texturePath);

  MaterialUniforms uniforms{};
  uniforms.baseColor[0] = this->baseColor.r;
  uniforms.baseColor[1] = this->baseColor.g;
  uniforms.baseColor[2] = this->baseColor.b;
  uniforms.baseColor[3] = this->baseColor.a;
  uniforms.flags[0] = this->baseColorTexture != nullptr ? 1 : 0;
  uniforms.flags[1] = this->flipTextureV ? 1 : 0;
  uniforms.flags[2] = this->textureSRGB ? 1 : 0;
  uniforms.flags[3] = 0;

  const rhi::BufferDesc bufferDesc{sizeof(MaterialUniforms),
                                   rhi::BufferUsage::Uniform, false};
  this->materialUniforms = this->device->createBuffer(bufferDesc, &uniforms);

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter =
      this->linearFilter ? rhi::Filter::Linear : rhi::Filter::Nearest;
  samplerDesc.magFilter = samplerDesc.minFilter;
  samplerDesc.wrapU =
      this->repeatTexture ? rhi::WrapMode::Repeat : rhi::WrapMode::ClampToEdge;
  samplerDesc.wrapV = samplerDesc.wrapU;
  this->sampler = this->device->createSampler(samplerDesc);

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shader.getHandle();
  pipelineDesc.vertexLayout = meshVertexLayout();
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend =
      this->state.blend ? rhi::BlendMode::Alpha : rhi::BlendMode::None;
  pipelineDesc.cull = toRHICullMode(this->state.cull);
  pipelineDesc.depthTest = this->state.depthTest;
  pipelineDesc.depthWrite = this->state.depthWrite;
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA16F;
  pipelineDesc.hasColor = true;
  pipelineDesc.hasDepth = true;
  this->pipeline = this->device->createPipeline(pipelineDesc);

  return this->materialUniforms && this->sampler && this->pipeline;
}

void Material::bind(rhi::CommandList &commandList) const {
  if (!this->pipeline)
    return;

  commandList.bindPipeline(this->pipeline);
  commandList.bindUniformBuffer(2, this->materialUniforms);
  commandList.bindTexture(0, this->baseColorTexture != nullptr
                                 ? this->baseColorTexture->getHandle()
                                 : rhi::TextureHandle{});
  commandList.bindSampler(0, this->sampler);
}

} // namespace celeste::render
