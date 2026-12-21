#include "engine/render/screen_distortion_pass.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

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
  displacementLayout.textures = {{"uTexture", 0}};
  displacementLayout.pushConstantSize = 16;
  if (!this->displacementShader.load(
          device, assetRoot + "/shaders/component.vert",
          assetRoot + "/shaders/component.frag", displacementLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout distortLayout;
  distortLayout.textures = {{"uScene", 0}, {"uDisplacement", 1}};
  if (!this->distortShader.load(device, assetRoot + "/shaders/post/quad.vert",
                                assetRoot + "/shaders/post/distort.frag",
                                distortLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->displacementShader.getHandle();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{sizeof(BurstVertex),
                        {{0, rhi::VertexFormat::Float2, 0},
                         {1, rhi::VertexFormat::Float2, 8},
                         {2, rhi::VertexFormat::Float4, 16}}};
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend = rhi::BlendMode::Alpha;
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA8;
  pipelineDesc.hasColor = true;
  pipelineDesc.hasDepth = false;
  this->displacementPipeline = device.createPipeline(pipelineDesc);

  pipelineDesc.shader = this->distortShader.getHandle();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{sizeof(float) * 2, {{0, rhi::VertexFormat::Float2, 0}}};
  pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
  pipelineDesc.blend = rhi::BlendMode::None;
  this->distortPipeline = device.createPipeline(pipelineDesc);

  const rhi::BufferDesc burstDesc{
      sizeof(BurstVertex) * ScreenDistortionPass::MAX_BURSTS * 6,
      rhi::BufferUsage::Vertex, true};
  this->burstVertexBuffer = device.createBuffer(burstDesc, nullptr);

  const float quadVertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                                -1.0f, 1.0f,  1.0f, 1.0f};
  const rhi::BufferDesc quadDesc{sizeof(quadVertices), rhi::BufferUsage::Vertex,
                                 false};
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
    textureDesc.sampled = true;
    textureDesc.renderTarget = false;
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
    rhi::CommandList &commandList, const RenderTargetRef &target,
    const View2D &view, bool pixelSnap,
    const std::vector<ScreenDistortionBurst> &bursts) const {
  if (!this->displacementPipeline || !target.handle)
    return;

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = 0.5f;
  clear.g = 0.5f;
  clear.b = 0.0f;
  clear.a = 1.0f;
  commandList.beginRenderTarget(target.handle, clear);

  const float viewWidth = std::max(view.size.getX(), 1.0f);
  const float viewHeight = std::max(view.size.getY(), 1.0f);
  const View2D snapped = snapView2D(
      view, pixelSnap, static_cast<float>(target.width) / viewWidth);
  const float scaleX = static_cast<float>(target.width) / viewWidth;
  const float scaleY = static_cast<float>(target.height) / viewHeight;

  std::vector<BurstVertex> vertices;
  const std::size_t count =
      std::min(bursts.size(), ScreenDistortionPass::MAX_BURSTS);
  vertices.reserve(count * 6);

  for (std::size_t i = 0; i < count; ++i) {
    const ScreenDistortionBurst &burst = bursts[i];
    if (burst.radius <= 0.0f || burst.alpha <= 0.0f)
      continue;

    const float centerX =
        (burst.center.getX() - snapped.position.getX()) * scaleX;
    const float centerY =
        (burst.center.getY() - snapped.position.getY()) * scaleY;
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
    const float resolution[4] = {static_cast<float>(target.width),
                                 static_cast<float>(target.height), 0.0f, 0.0f};
    commandList.setPushConstants(resolution, sizeof(resolution));
    commandList.bindTexture(0, this->circleTexture);
    commandList.bindSampler(0, this->circleSampler);
    commandList.updateBuffer(this->burstVertexBuffer, 0, vertices.data(),
                             vertices.size() * sizeof(BurstVertex));
    commandList.bindVertexBuffer(this->burstVertexBuffer);
    commandList.draw(static_cast<std::uint32_t>(vertices.size()));
  }

  commandList.endRenderTarget();
}

void ScreenDistortionPass::recordDistort(
    rhi::CommandList &commandList, const RenderTargetRef &scene,
    const RenderTargetRef &displacement, const RenderTargetRef &target) const {
  if (!this->distortPipeline || !target.handle || !scene.colorTexture ||
      !displacement.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->distortPipeline);
  commandList.bindVertexBuffer(this->fullscreenQuad);
  commandList.bindTexture(0, scene.colorTexture);
  commandList.bindSampler(0, scene.sampler);
  commandList.bindTexture(1, displacement.colorTexture);
  commandList.bindSampler(1, displacement.sampler);
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
