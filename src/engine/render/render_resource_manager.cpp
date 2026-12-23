#include "engine/render/render_resource_manager.h"

#include "engine/render/material_desc.h"
#include "engine/render/mesh_data.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <cstdint>
#include <utility>

namespace celeste::render {

namespace {

struct MaterialUniforms {
  float baseColor[4];
  int32_t flags[4];
};

ShaderLayout materialShaderLayout() {
  ShaderLayout layout;
  layout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("Frame", 0, rhi::DescriptorType::UniformBuffer,
                        rhi::ShaderStageMask::AllGraphics),
      descriptorBinding("uShadowMap", 1, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  layout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("Material", 0, rhi::DescriptorType::UniformBuffer,
                        rhi::ShaderStageMask::Fragment),
      descriptorBinding("uBaseColorTexture", 1,
                        rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  layout.pushConstants = rhi::PushConstantRangeDesc{
      .blockName = "PushConstants",
      .stages = rhi::ShaderStageMask::AllGraphics,
      .offset = 0,
      .size = 128,
  };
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

void RenderResourceManager::initialize(rhi::RenderDevice &device) {
  this->shutdown();
  this->device = &device;
}

void RenderResourceManager::shutdown() {
  for (auto &material : this->materials) {
    if (material != nullptr && material->valid)
      this->destroyMaterial(*material);
  }
  this->materials.clear();

  for (GpuMesh &mesh : this->meshes) {
    if (!mesh.valid || this->device == nullptr)
      continue;
    if (mesh.indexBuffer)
      this->device->destroyBuffer(mesh.indexBuffer);
    if (mesh.vertexBuffer)
      this->device->destroyBuffer(mesh.vertexBuffer);
  }
  this->meshes.clear();

  for (GpuTexture &texture : this->textures) {
    if (!texture.valid || this->device == nullptr)
      continue;
    if (texture.sampler)
      this->device->destroySampler(texture.sampler);
    if (texture.texture)
      this->device->destroyTexture(texture.texture);
  }
  this->textures.clear();

  this->device = nullptr;
}

void RenderResourceManager::createTexture(TextureResourceId id,
                                          const TextureUpload &upload,
                                          const rhi::SamplerDesc &sampler) {
  if (this->device == nullptr || !id)
    return;

  if (id.id >= this->textures.size())
    this->textures.resize(id.id + 1);

  GpuTexture &slot = this->textures[id.id];
  if (slot.valid) {
    if (slot.sampler)
      this->device->destroySampler(slot.sampler);
    if (slot.texture)
      this->device->destroyTexture(slot.texture);
    slot = GpuTexture{};
  }

  rhi::TextureDesc desc;
  desc.width = upload.width;
  desc.height = upload.height;
  desc.format = upload.format;
  desc.usage = rhi::TextureUsage::Sampled;

  const void *pixels =
      upload.pixels.empty() ? nullptr : upload.pixels.data();
  slot.texture = this->device->createTexture(desc, pixels);
  if (!slot.texture)
    return;

  slot.sampler = this->device->createSampler(sampler);
  if (!slot.sampler) {
    this->device->destroyTexture(slot.texture);
    slot = GpuTexture{};
    return;
  }

  slot.width = upload.width;
  slot.height = upload.height;
  slot.valid = true;
}

void RenderResourceManager::updateTextureSampler(
    TextureResourceId id, const rhi::SamplerDesc &sampler) {
  if (this->device == nullptr || id.id >= this->textures.size())
    return;

  GpuTexture &slot = this->textures[id.id];
  if (!slot.valid)
    return;

  if (slot.sampler)
    this->device->destroySampler(slot.sampler);
  slot.sampler = this->device->createSampler(sampler);
}

void RenderResourceManager::destroyTexture(TextureResourceId id) {
  if (id.id >= this->textures.size())
    return;

  GpuTexture &slot = this->textures[id.id];
  if (!slot.valid || this->device == nullptr)
    return;

  if (slot.sampler)
    this->device->destroySampler(slot.sampler);
  if (slot.texture)
    this->device->destroyTexture(slot.texture);
  slot = GpuTexture{};
}

void RenderResourceManager::createMesh(MeshResourceId id,
                                       const MeshData &data) {
  if (this->device == nullptr || !id)
    return;

  if (id.id >= this->meshes.size())
    this->meshes.resize(id.id + 1);

  GpuMesh &slot = this->meshes[id.id];
  if (slot.valid) {
    if (slot.indexBuffer)
      this->device->destroyBuffer(slot.indexBuffer);
    if (slot.vertexBuffer)
      this->device->destroyBuffer(slot.vertexBuffer);
    slot = GpuMesh{};
  }

  if (data.vertices.empty() || data.indices.empty())
    return;

  rhi::BufferDesc vertexDesc;
  vertexDesc.size = data.vertices.size() * sizeof(Vertex3D);
  vertexDesc.usage = rhi::BufferUsage::Vertex;
  slot.vertexBuffer =
      this->device->createBuffer(vertexDesc, data.vertices.data());
  rhi::BufferDesc indexDesc;
  indexDesc.size = data.indices.size() * sizeof(std::uint32_t);
  indexDesc.usage = rhi::BufferUsage::Index;
  slot.indexBuffer =
      this->device->createBuffer(indexDesc, data.indices.data());
  if (!slot.vertexBuffer || !slot.indexBuffer) {
    if (slot.indexBuffer)
      this->device->destroyBuffer(slot.indexBuffer);
    if (slot.vertexBuffer)
      this->device->destroyBuffer(slot.vertexBuffer);
    slot = GpuMesh{};
    return;
  }

  slot.indexCount = static_cast<std::uint32_t>(data.indices.size());
  slot.boundsMin = data.boundsMin;
  slot.boundsMax = data.boundsMax;
  slot.valid = true;
}

void RenderResourceManager::destroyMesh(MeshResourceId id) {
  if (id.id >= this->meshes.size())
    return;

  GpuMesh &slot = this->meshes[id.id];
  if (!slot.valid || this->device == nullptr)
    return;

  if (slot.indexBuffer)
    this->device->destroyBuffer(slot.indexBuffer);
  if (slot.vertexBuffer)
    this->device->destroyBuffer(slot.vertexBuffer);
  slot = GpuMesh{};
}

void RenderResourceManager::destroyMaterial(GpuMaterial &material) {
  if (this->device != nullptr) {
    if (material.pipeline)
      this->device->destroyPipeline(material.pipeline);
    if (material.uniformBuffer)
      this->device->destroyBuffer(material.uniformBuffer);
    if (material.sampler)
      this->device->destroySampler(material.sampler);
  }

  material.shader.destroy();
  material.pipeline = {};
  material.uniformBuffer = {};
  material.sampler = {};
  material.valid = false;
}

void RenderResourceManager::createMaterial(MaterialResourceId id,
                                           const MaterialResourceDesc &desc) {
  if (this->device == nullptr || !id)
    return;

  if (id.id >= this->materials.size())
    this->materials.resize(id.id + 1);

  if (this->materials[id.id] != nullptr)
    this->materials[id.id].reset();

  auto material = std::make_unique<GpuMaterial>();
  if (!material->shader.load(*this->device, desc.vertexShaderPath,
                             desc.fragmentShaderPath,
                             materialShaderLayout())) {
    return;
  }

  material->baseColorTexture = desc.baseColorTexture;
  material->state = desc.renderState;

  MaterialUniforms uniforms{};
  uniforms.baseColor[0] = desc.baseColor.r;
  uniforms.baseColor[1] = desc.baseColor.g;
  uniforms.baseColor[2] = desc.baseColor.b;
  uniforms.baseColor[3] = desc.baseColor.a;
  uniforms.flags[0] = desc.baseColorTexture ? 1 : 0;
  uniforms.flags[1] = desc.flipTextureV ? 1 : 0;
  uniforms.flags[2] = desc.textureSRGB ? 1 : 0;
  uniforms.flags[3] = 0;

  rhi::BufferDesc bufferDesc;
  bufferDesc.size = sizeof(MaterialUniforms);
  bufferDesc.usage = rhi::BufferUsage::Uniform;
  material->uniformBuffer =
      this->device->createBuffer(bufferDesc, &uniforms);

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter =
      desc.linearFilter ? rhi::Filter::Linear : rhi::Filter::Nearest;
  samplerDesc.magFilter = samplerDesc.minFilter;
  samplerDesc.wrapU =
      desc.repeatTexture ? rhi::WrapMode::Repeat : rhi::WrapMode::ClampToEdge;
  samplerDesc.wrapV = samplerDesc.wrapU;
  material->sampler = this->device->createSampler(samplerDesc);

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = material->shader.getHandle();
  pipelineDesc.layout = material->shader.getLayout();
  pipelineDesc.vertexLayout = meshVertexLayout();
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend =
      desc.renderState.blend ? rhi::BlendMode::Alpha : rhi::BlendMode::None;
  pipelineDesc.cull = toRHICullMode(desc.renderState.cull);
  pipelineDesc.depthTest = desc.renderState.depthTest;
  pipelineDesc.depthWrite = desc.renderState.depthWrite;
  pipelineDesc.target.hasColor = true;
  pipelineDesc.target.colorFormat = rhi::TextureFormat::RGBA16F;
  pipelineDesc.target.hasDepth = true;
  pipelineDesc.target.depthFormat = rhi::TextureFormat::Depth24;
  material->pipeline = this->device->createPipeline(pipelineDesc);

  if (!material->uniformBuffer || !material->sampler || !material->pipeline) {
    this->destroyMaterial(*material);
    return;
  }

  material->valid = true;
  this->materials[id.id] = std::move(material);
}

void RenderResourceManager::destroyMaterial(MaterialResourceId id) {
  if (id.id >= this->materials.size())
    return;

  auto &slot = this->materials[id.id];
  if (slot == nullptr)
    return;

  if (slot->valid)
    this->destroyMaterial(*slot);
  slot.reset();
}

const GpuTexture *
RenderResourceManager::getTexture(TextureResourceId id) const {
  if (!id || id.id >= this->textures.size())
    return nullptr;

  const GpuTexture &texture = this->textures[id.id];
  return texture.valid ? &texture : nullptr;
}

const GpuMesh *RenderResourceManager::getMesh(MeshResourceId id) const {
  if (!id || id.id >= this->meshes.size())
    return nullptr;

  const GpuMesh &mesh = this->meshes[id.id];
  return mesh.valid ? &mesh : nullptr;
}

const GpuMaterial *
RenderResourceManager::getMaterial(MaterialResourceId id) const {
  if (!id || id.id >= this->materials.size())
    return nullptr;

  const auto &material = this->materials[id.id];
  if (material == nullptr || !material->valid)
    return nullptr;
  return material.get();
}

} // namespace celeste::render
