#include "engine/render/renderer3d.h"

#include "engine/render/mesh_data.h"
#include "engine/render/descriptor_set_arena.h"
#include "engine/render/render_resource_manager.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace celeste::render {

using namespace celeste::math;

namespace {

Mat4 toNormalMatrix4(const Mat3 &normal) {
  Mat4 result;
  result.m[0] = normal.m[0];
  result.m[1] = normal.m[1];
  result.m[2] = normal.m[2];
  result.m[4] = normal.m[3];
  result.m[5] = normal.m[4];
  result.m[6] = normal.m[5];
  result.m[8] = normal.m[6];
  result.m[9] = normal.m[7];
  result.m[10] = normal.m[8];
  return result;
}

} // namespace

bool Renderer3D::create(rhi::RenderDevice &device,
                        const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout shadowLayout;
  shadowLayout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("Frame", 0, rhi::DescriptorType::UniformBuffer,
                        rhi::ShaderStageMask::AllGraphics),
  }});
  shadowLayout.pushConstants = rhi::PushConstantRangeDesc{
      .blockName = "PushConstants",
      .stages = rhi::ShaderStageMask::AllGraphics,
      .offset = 0,
      .size = 128,
  };
  if (!this->shadowShader.load(device, assetRoot + "/shaders/3d/shadow.vert",
                               assetRoot + "/shaders/3d/shadow.frag",
                               shadowLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shadowShader.getHandle();
  pipelineDesc.layout = this->shadowShader.getLayout();
  pipelineDesc.vertexLayout = meshVertexLayout();
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend = rhi::BlendMode::None;
  pipelineDesc.cull = rhi::CullMode::Back;
  pipelineDesc.depthTest = true;
  pipelineDesc.depthWrite = true;
  pipelineDesc.target.hasColor = false;
  pipelineDesc.target.hasDepth = true;
  pipelineDesc.target.depthFormat = rhi::TextureFormat::Depth24;
  this->shadowPipeline = device.createPipeline(pipelineDesc);

  rhi::BufferDesc frameDesc;
  frameDesc.size = sizeof(FrameUniforms);
  frameDesc.usage = rhi::BufferUsage::Uniform;
  frameDesc.memory = rhi::MemoryAccess::HostVisible;
  for (std::size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    this->frameUniformBuffers[i] = device.createBuffer(frameDesc, nullptr);
  }

  const std::uint32_t whitePixel = 0xFFFFFFFFu;
  rhi::TextureDesc fallbackDesc;
  fallbackDesc.width = 1;
  fallbackDesc.height = 1;
  fallbackDesc.format = rhi::TextureFormat::RGBA8;
  fallbackDesc.usage = rhi::TextureUsage::Sampled;
  this->fallbackTexture = device.createTexture(fallbackDesc, &whitePixel);

  rhi::SamplerDesc fallbackSamplerDesc;
  this->fallbackSampler = device.createSampler(fallbackSamplerDesc);

  if (!this->shadowPipeline) {
    this->destroy();
    return false;
  }
  for (std::size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    if (!this->frameUniformBuffers[i]) {
      this->destroy();
      return false;
    }
  }
  if (!this->fallbackTexture || !this->fallbackSampler) {
    this->destroy();
    return false;
  }

  return true;
}

void Renderer3D::destroy() {
  if (this->device != nullptr) {
    if (this->shadowPipeline)
      this->device->destroyPipeline(this->shadowPipeline);
    for (std::size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
      if (this->frameUniformBuffers[i])
        this->device->destroyBuffer(this->frameUniformBuffers[i]);
      this->frameUniformBuffers[i] = {};
    }
    if (this->fallbackTexture)
      this->device->destroyTexture(this->fallbackTexture);
    if (this->fallbackSampler)
      this->device->destroySampler(this->fallbackSampler);
  }

  this->shadowShader.destroy();
  this->device = nullptr;
  this->shadowPipeline = {};
  this->fallbackTexture = {};
  this->fallbackSampler = {};
}

bool Renderer3D::computeLightSpace(FrameData &frame) const {
  if (frame.lighting.shadowLightIndex < 0)
    return false;

  Vec3 boundsMin{std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max()};
  Vec3 boundsMax{std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest()};
  bool hasBounds = false;

  for (const DrawItem &item : frame.items) {
    if (item.mesh == nullptr || item.material == nullptr || !item.castShadow ||
        item.material->state.blend)
      continue;

    const Vec3 &min = item.mesh->boundsMin;
    const Vec3 &max = item.mesh->boundsMax;

    for (int x = 0; x < 2; x++) {
      for (int y = 0; y < 2; y++) {
        for (int z = 0; z < 2; z++) {
          const Vec3 corner = item.model.transformPoint(
              {x == 0 ? min.x : max.x, y == 0 ? min.y : max.y,
               z == 0 ? min.z : max.z});
          boundsMin.x = std::min(boundsMin.x, corner.x);
          boundsMin.y = std::min(boundsMin.y, corner.y);
          boundsMin.z = std::min(boundsMin.z, corner.z);
          boundsMax.x = std::max(boundsMax.x, corner.x);
          boundsMax.y = std::max(boundsMax.y, corner.y);
          boundsMax.z = std::max(boundsMax.z, corner.z);
          hasBounds = true;
        }
      }
    }
  }

  if (!hasBounds)
    return false;

  const Vec3 center = (boundsMin + boundsMax) * 0.5f;
  const float radius = std::max((boundsMax - boundsMin).length() * 0.5f, 0.5f);

  Vec3 lightDirection =
      frame.lighting.directionalLights[frame.lighting.shadowLightIndex]
          .direction;
  if (lightDirection.length() <= 0.0001f)
    lightDirection = {0.0f, -1.0f, 0.0f};
  else
    lightDirection = lightDirection.normalized();

  Vec3 up{0.0f, 1.0f, 0.0f};
  if (std::abs(Vec3::dot(lightDirection, up)) > 0.99f)
    up = {0.0f, 0.0f, 1.0f};

  const float distance = radius * 2.0f + 1.0f;
  const Vec3 lightPosition = center - lightDirection * distance;
  const Mat4 lightView = Mat4::lookAt(lightPosition, center, up);
  const Mat4 lightProjection = Mat4::orthographic(
      -radius, radius, -radius, radius, 0.1f, radius * 4.0f + 10.0f);

  frame.lightSpaceMatrix = lightProjection * lightView;
  return true;
}

bool Renderer3D::prepareFrame(const ViewPacket &view,
                              const RenderGroupPacket &group,
                              const WorldPacket &world,
                              const RenderResourceManager &resources,
                              std::uint32_t frameSlot, FrameData &out) const {
  out = FrameData{};
  out.view = view.view3D;
  out.lighting = world.lighting;
  out.background = {group.presentation.background.x,
                    group.presentation.background.y,
                    group.presentation.background.z};
  out.frameSlot = frameSlot;
  out.items.reserve(world.meshes.size());

  for (const MeshDrawPacket &packet : world.meshes) {
    const GpuMesh *mesh = resources.getMesh(packet.mesh);
    const GpuMaterial *material = resources.getMaterial(packet.material);
    if (mesh == nullptr || material == nullptr)
      continue;

    DrawItem item;
    item.mesh = mesh;
    item.material = material;
    item.model = packet.model;
    item.normal = Mat3::normalMatrix(item.model);
    item.worldCenter = item.model.transformPoint(
        (mesh->boundsMin + mesh->boundsMax) * 0.5f);
    item.viewDepth = -view.view3D.view.transformPoint(item.worldCenter).z;
    item.castShadow = packet.castShadow;
    out.items.push_back(item);
  }

  out.shadowEnabled = this->computeLightSpace(out);
  return true;
}

void Renderer3D::uploadFrameUniforms(rhi::CommandList &commandList,
                                     const FrameData &frame) const {
  FrameUniforms uniforms{};
  uniforms.viewProjection = frame.view.projection * frame.view.view;
  uniforms.lightSpaceMatrix = frame.lightSpaceMatrix;
  uniforms.cameraPosition[0] = frame.view.position.x;
  uniforms.cameraPosition[1] = frame.view.position.y;
  uniforms.cameraPosition[2] = frame.view.position.z;
  uniforms.cameraPosition[3] = 1.0f;
  uniforms.ambientColor[0] = frame.lighting.ambient.x;
  uniforms.ambientColor[1] = frame.lighting.ambient.y;
  uniforms.ambientColor[2] = frame.lighting.ambient.z;
  uniforms.ambientColor[3] = 1.0f;
  for (int i = 0; i < MAX_DIRECTIONAL_LIGHTS; i++) {
    const DirectionalLightData &light = frame.lighting.directionalLights[i];
    uniforms.lightDirections[i][0] = light.direction.x;
    uniforms.lightDirections[i][1] = light.direction.y;
    uniforms.lightDirections[i][2] = light.direction.z;
    uniforms.lightColors[i][0] = light.color.x;
    uniforms.lightColors[i][1] = light.color.y;
    uniforms.lightColors[i][2] = light.color.z;
  }
  uniforms.params[0] = static_cast<float>(frame.lighting.directionalLightCount);
  uniforms.params[1] = frame.shadowEnabled ? 1.0f : 0.0f;
  uniforms.params[2] = static_cast<float>(frame.lighting.shadowLightIndex);

  const std::size_t slot = frame.frameSlot % MAX_FRAMES_IN_FLIGHT;
  commandList.updateBuffer(this->frameUniformBuffers[slot], 0, &uniforms,
                           sizeof(uniforms));
}

void Renderer3D::drawMesh(rhi::CommandList &commandList,
                          const DrawItem &item) const {
  const ObjectPushConstants push{
      .model = item.model,
      .normalMatrix = toNormalMatrix4(item.normal),
  };
  commandList.pushConstants(rhi::ShaderStageMask::AllGraphics, 0, &push,
                            sizeof(push));
  commandList.bindVertexBuffer(0, item.mesh->vertexBuffer);
  commandList.bindIndexBuffer(item.mesh->indexBuffer);
  commandList.drawIndexed(item.mesh->indexCount);
}

void Renderer3D::recordShadowPass(rhi::CommandList &commandList,
                                  DescriptorSetArena &descriptorSets,
                                  const FrameData &frame,
                                  const RenderTargetRef &shadowTarget) const {
  if (!this->shadowPipeline || !shadowTarget.handle)
    return;

  rhi::RenderPassDesc passDesc;
  passDesc.target = shadowTarget.handle;
  passDesc.colorLoad = rhi::LoadOp::Load;
  passDesc.depthLoad = rhi::LoadOp::Clear;
  passDesc.depthStore = rhi::StoreOp::Store;
  passDesc.depthClear = 1.0f;
  commandList.beginRenderPass(passDesc);
  commandList.bindPipeline(this->shadowPipeline);
  this->uploadFrameUniforms(commandList, frame);
  const std::size_t slot = frame.frameSlot % MAX_FRAMES_IN_FLIGHT;

  rhi::DescriptorSetDesc frameSetDesc;
  frameSetDesc.layout = this->shadowShader.getDescriptorSetLayout(0);
  frameSetDesc.entries.push_back(
      rhi::DescriptorSetEntry{0, rhi::BufferBinding{
                                      this->frameUniformBuffers[slot], 0, 0}});
  const rhi::DescriptorSetHandle frameSet =
      descriptorSets.create(frameSetDesc);
  if (!frameSet) {
    commandList.endRenderPass();
    return;
  }
  commandList.bindDescriptorSet(0, frameSet);

  for (const DrawItem &item : frame.items) {
    if (item.mesh == nullptr || item.material == nullptr)
      continue;
    if (!item.castShadow || item.material->state.blend)
      continue;
    this->drawMesh(commandList, item);
  }

  commandList.endRenderPass();
}

void Renderer3D::recordForwardPass(
    rhi::CommandList &commandList, DescriptorSetArena &descriptorSets,
    const FrameData &frame,
    const RenderTargetRef &target, const RenderTargetRef *shadowTarget,
    const RenderResourceManager &resources) const {
  if (!target.handle || !target.colorTexture)
    return;

  rhi::RenderPassDesc passDesc;
  passDesc.target = target.handle;
  passDesc.colorLoad = rhi::LoadOp::Clear;
  passDesc.colorStore = rhi::StoreOp::Store;
  passDesc.colorClear = rhi::ClearColor{
      frame.background.x, frame.background.y, frame.background.z, 1.0f};
  passDesc.depthLoad = rhi::LoadOp::Clear;
  passDesc.depthStore = rhi::StoreOp::Store;
  passDesc.depthClear = 1.0f;
  commandList.beginRenderPass(passDesc);
  this->uploadFrameUniforms(commandList, frame);

  const std::size_t slot = frame.frameSlot % MAX_FRAMES_IN_FLIGHT;
  rhi::TextureHandle shadowTexture = this->fallbackTexture;
  rhi::SamplerHandle shadowSampler = this->fallbackSampler;
  if (frame.shadowEnabled && shadowTarget != nullptr &&
      shadowTarget->depthTexture) {
    shadowTexture = shadowTarget->depthTexture;
    shadowSampler = shadowTarget->sampler;
  }

  std::vector<const DrawItem *> opaque;
  std::vector<const DrawItem *> transparent;
  for (const DrawItem &item : frame.items) {
    if (item.mesh == nullptr || item.material == nullptr)
      continue;
    if (item.material->state.blend)
      transparent.push_back(&item);
    else
      opaque.push_back(&item);
  }

  std::stable_sort(
      opaque.begin(), opaque.end(), [](const DrawItem *a, const DrawItem *b) {
        if (a->material != b->material)
          return std::less<const GpuMaterial *>{}(a->material, b->material);
        return a->viewDepth < b->viewDepth;
      });
  std::stable_sort(
      transparent.begin(), transparent.end(),
      [](const DrawItem *a, const DrawItem *b) {
        return a->viewDepth > b->viewDepth;
      });

  const GpuMaterial *currentMaterial = nullptr;
  auto bindMaterial = [&](const GpuMaterial &material) -> bool {
    if (currentMaterial == &material)
      return true;

    commandList.bindPipeline(material.pipeline);

    rhi::DescriptorSetDesc frameSetDesc;
    frameSetDesc.layout = material.shader.getDescriptorSetLayout(0);
    frameSetDesc.entries.push_back(
        rhi::DescriptorSetEntry{0, rhi::BufferBinding{
                                        this->frameUniformBuffers[slot], 0, 0}});
    frameSetDesc.entries.push_back(
        rhi::DescriptorSetEntry{1, rhi::TextureSamplerBinding{
                                        shadowTexture, shadowSampler}});
    const rhi::DescriptorSetHandle frameSet =
        descriptorSets.create(frameSetDesc);
    if (!frameSet)
      return false;

    rhi::TextureHandle baseColorTexture = this->fallbackTexture;
    rhi::SamplerHandle baseColorSampler = material.sampler
                                              ? material.sampler
                                              : this->fallbackSampler;
    if (material.baseColorTexture) {
      const GpuTexture *texture =
          resources.getTexture(material.baseColorTexture);
      if (texture != nullptr) {
        baseColorTexture = texture->texture;
        baseColorSampler = material.sampler;
      }
    }

    rhi::DescriptorSetDesc materialSetDesc;
    materialSetDesc.layout = material.shader.getDescriptorSetLayout(1);
    materialSetDesc.entries.push_back(rhi::DescriptorSetEntry{
        0, rhi::BufferBinding{material.uniformBuffer, 0, 0}});
    materialSetDesc.entries.push_back(rhi::DescriptorSetEntry{
        1, rhi::TextureSamplerBinding{baseColorTexture, baseColorSampler}});
    const rhi::DescriptorSetHandle materialSet =
        descriptorSets.create(materialSetDesc);
    if (!materialSet)
      return false;

    commandList.bindDescriptorSet(0, frameSet);
    commandList.bindDescriptorSet(1, materialSet);
    currentMaterial = &material;
    return true;
  };

  for (const DrawItem *item : opaque) {
    if (bindMaterial(*item->material))
      this->drawMesh(commandList, *item);
  }

  for (const DrawItem *item : transparent) {
    if (bindMaterial(*item->material))
      this->drawMesh(commandList, *item);
  }

  commandList.endRenderPass();
}

} // namespace celeste::render
