#include "engine/render/screen_distortion_pass.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/render/descriptor_set_arena.h"

#include <algorithm>
#include <cmath>

#include <stb_image.h>

namespace celeste::render {

using namespace celeste::math;

bool ScreenDistortionPass::create(rhi::RenderDevice &device,
                                  const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout displacementLayout;
  displacementLayout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("uTexture", 0, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  displacementLayout.pushConstants = rhi::PushConstantRangeDesc{
      .blockName = "PushConstants",
      .stages = rhi::ShaderStageMask::AllGraphics,
      .offset = 0,
      .size = 128,
  };
  if (!this->displacementShader.load(
          device, assetRoot + "/shaders/component.vert",
          assetRoot + "/shaders/component.frag", displacementLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout distortLayout;
  distortLayout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("uScene", 0, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
      descriptorBinding("uDisplacement", 1,
                        rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  if (!this->distortShader.loadFullscreen(
          device, assetRoot + "/shaders/post/distort.frag", distortLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->displacementShader.getHandle();
  pipelineDesc.layout = this->displacementShader.getLayout();
  pipelineDesc.vertexLayout = rhi::VertexLayout{
      .bindings = {{0, sizeof(BurstVertex),
                    rhi::VertexInputRate::PerVertex}},
      .attributes =
          {
              {0, 0, rhi::VertexFormat::Float2, 0},
              {1, 0, rhi::VertexFormat::Float2, 8},
              {2, 0, rhi::VertexFormat::Float4, 16},
          },
  };
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend = rhi::BlendMode::Alpha;
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.target.hasColor = true;
  pipelineDesc.target.colorFormat = rhi::TextureFormat::RGBA8;
  pipelineDesc.target.hasDepth = false;
  this->displacementPipeline = device.createPipeline(pipelineDesc);

  pipelineDesc.shader = this->distortShader.getHandle();
  pipelineDesc.layout = this->distortShader.getLayout();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{
          .bindings = {{0, sizeof(float) * 2,
                        rhi::VertexInputRate::PerVertex}},
          .attributes = {{0, 0, rhi::VertexFormat::Float2, 0}},
      };
  pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
  pipelineDesc.blend = rhi::BlendMode::None;
  this->distortPipeline = device.createPipeline(pipelineDesc);

  rhi::BufferDesc burstDesc;
  burstDesc.size = sizeof(BurstVertex) * ScreenDistortionPass::MAX_BURSTS * 6;
  burstDesc.usage = rhi::BufferUsage::Vertex;
  burstDesc.memory = rhi::MemoryAccess::HostVisible;
  this->burstVertexBuffer = device.createBuffer(burstDesc, nullptr);

  const float quadVertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                                -1.0f, 1.0f,  1.0f, 1.0f};
  rhi::BufferDesc quadDesc;
  quadDesc.size = sizeof(quadVertices);
  quadDesc.usage = rhi::BufferUsage::Vertex;
  this->fullscreenQuad = device.createBuffer(quadDesc, quadVertices);

  int width = 0;
  int height = 0;
  int channels = 0;
  const std::string texturePath = assetRoot + "/textures/displacement_circle.png";
  unsigned char *pixels = stbi_load(texturePath.c_str(), &width, &height,
                                    &channels, 4);
  if (pixels != nullptr) {
    rhi::TextureDesc textureDesc;
    textureDesc.width = width;
    textureDesc.height = height;
    textureDesc.format = rhi::TextureFormat::RGBA8;
    textureDesc.usage = rhi::TextureUsage::Sampled;
    this->circleTexture = device.createTexture(textureDesc, pixels);
    stbi_image_free(pixels);
  }

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter = rhi::Filter::Linear;
  samplerDesc.magFilter = rhi::Filter::Linear;
  samplerDesc.wrapU = rhi::WrapMode::ClampToEdge;
  samplerDesc.wrapV = rhi::WrapMode::ClampToEdge;
  this->circleSampler = device.createSampler(samplerDesc);

  if (!this->displacementPipeline || !this->distortPipeline ||
      !this->burstVertexBuffer || !this->fullscreenQuad ||
      !this->circleTexture || !this->circleSampler) {
    this->destroy();
    return false;
  }

  return true;
}

void ScreenDistortionPass::destroy() {
  if (this->device != nullptr) {
    if (this->displacementPipeline)
      this->device->destroyPipeline(this->displacementPipeline);
    if (this->distortPipeline)
      this->device->destroyPipeline(this->distortPipeline);
    if (this->burstVertexBuffer)
      this->device->destroyBuffer(this->burstVertexBuffer);
    if (this->fullscreenQuad)
      this->device->destroyBuffer(this->fullscreenQuad);
    if (this->circleTexture)
      this->device->destroyTexture(this->circleTexture);
    if (this->circleSampler)
      this->device->destroySampler(this->circleSampler);
  }

  this->displacementShader.destroy();
  this->distortShader.destroy();

  this->device = nullptr;
  this->displacementPipeline = {};
  this->distortPipeline = {};
  this->burstVertexBuffer = {};
  this->fullscreenQuad = {};
  this->circleTexture = {};
  this->circleSampler = {};
}

void ScreenDistortionPass::recordDisplacement(
    rhi::CommandList &commandList, DescriptorSetArena &descriptorSets,
    const RenderTargetRef &target,
    const View2D &rasterView, const math::Vec2 &pixelSize,
    const std::vector<ScreenDistortionBurst> &bursts) const {
  if (!this->displacementPipeline || !target.handle)
    return;

  rhi::RenderPassDesc passDesc;
  passDesc.target = target.handle;
  passDesc.colorLoad = rhi::LoadOp::Clear;
  passDesc.colorStore = rhi::StoreOp::Store;
  passDesc.colorClear = rhi::ClearColor{0.5f, 0.5f, 0.0f, 1.0f};
  commandList.beginRenderPass(passDesc);

  const float scaleX = 1.0f / std::max(pixelSize.getX(), 0.000001f);
  const float scaleY = 1.0f / std::max(pixelSize.getY(), 0.000001f);

  std::vector<BurstVertex> vertices;
  const std::size_t count =
      std::min(bursts.size(), ScreenDistortionPass::MAX_BURSTS);
  vertices.reserve(count * 6);

  for (std::size_t i = 0; i < count; ++i) {
    const ScreenDistortionBurst &burst = bursts[i];
    if (burst.radius <= 0.0f || burst.alpha <= 0.0f)
      continue;

    const float centerX =
        (burst.center.getX() - rasterView.position.getX()) * scaleX;
    const float centerY =
        (burst.center.getY() - rasterView.position.getY()) * scaleY;
    const float radiusX = burst.radius * scaleX;
    const float radiusY = burst.radius * scaleY;
    const float left = centerX - radiusX;
    const float top = centerY - radiusY;
    const float right = centerX + radiusX;
    const float bottom = centerY + radiusY;

    const BurstVertex tl{left, top, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, burst.alpha};
    const BurstVertex tr{right, top, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, burst.alpha};
    const BurstVertex br{right, bottom, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                         burst.alpha};
    const BurstVertex bl{left, bottom, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, burst.alpha};

    vertices.push_back(tl);
    vertices.push_back(tr);
    vertices.push_back(br);
    vertices.push_back(tl);
    vertices.push_back(br);
    vertices.push_back(bl);
  }

  if (!vertices.empty()) {
    commandList.bindPipeline(this->displacementPipeline);
    rhi::DescriptorSetDesc setDesc;
    setDesc.layout = this->displacementShader.getDescriptorSetLayout(0);
    setDesc.entries.push_back(rhi::DescriptorSetEntry{
        0, rhi::TextureSamplerBinding{this->circleTexture,
                                      this->circleSampler}});
    const rhi::DescriptorSetHandle set = descriptorSets.create(setDesc);
    if (!set) {
      commandList.endRenderPass();
      return;
    }
    commandList.bindDescriptorSet(0, set);
    const float resolution[4] = {static_cast<float>(target.width),
                                 static_cast<float>(target.height), 0.0f, 0.0f};
    commandList.pushConstants(rhi::ShaderStageMask::AllGraphics, 0, resolution,
                              sizeof(resolution));
    commandList.updateBuffer(this->burstVertexBuffer, 0, vertices.data(),
                             vertices.size() * sizeof(BurstVertex));
    commandList.bindVertexBuffer(0, this->burstVertexBuffer);
    commandList.draw(static_cast<std::uint32_t>(vertices.size()));
  }

  commandList.endRenderPass();
}

void ScreenDistortionPass::recordDistort(
    rhi::CommandList &commandList, DescriptorSetArena &descriptorSets,
    const RenderTargetRef &scene,
    const RenderTargetRef &displacement, const RenderTargetRef &target) const {
  if (!this->distortPipeline || !target.handle || !scene.colorTexture ||
      !displacement.colorTexture)
    return;

  rhi::RenderPassDesc passDesc;
  passDesc.target = target.handle;
  passDesc.colorLoad = rhi::LoadOp::Load;
  passDesc.colorStore = rhi::StoreOp::Store;
  commandList.beginRenderPass(passDesc);
  commandList.bindPipeline(this->distortPipeline);

  rhi::DescriptorSetDesc setDesc;
  setDesc.layout = this->distortShader.getDescriptorSetLayout(0);
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      0, rhi::TextureSamplerBinding{scene.colorTexture, scene.sampler}});
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      1, rhi::TextureSamplerBinding{displacement.colorTexture,
                                    displacement.sampler}});
  const rhi::DescriptorSetHandle set = descriptorSets.create(setDesc);
  if (!set) {
    commandList.endRenderPass();
    return;
  }
  commandList.bindVertexBuffer(0, this->fullscreenQuad);
  commandList.bindDescriptorSet(0, set);
  commandList.draw(4);
  commandList.endRenderPass();
}

} // namespace celeste::render
