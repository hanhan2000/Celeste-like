#include "engine/render/light2d_pass.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace celeste::render {

using namespace celeste::math;

namespace {

struct LightPushConstants {
  float rect[4];
  float params[4];
  float color[4];
};

struct ShadowPushConstants {
  float resolution[4];
};

struct AmbientPushConstants {
  float params[4];
};

struct BlendPushConstants {
  float params[4];
};

rhi::PipelineDesc makeFullscreenPipelineDesc(rhi::ShaderHandle shader,
                                             rhi::TextureFormat format) {
  rhi::PipelineDesc desc;
  desc.shader = shader;
  desc.vertexLayout =
      rhi::VertexLayout{sizeof(float) * 2, {{0, rhi::VertexFormat::Float2, 0}}};
  desc.topology = rhi::PrimitiveTopology::TriangleStrip;
  desc.blend = rhi::BlendMode::None;
  desc.cull = rhi::CullMode::None;
  desc.depthTest = false;
  desc.depthWrite = false;
  desc.colorFormat = format;
  desc.hasColor = true;
  desc.hasDepth = false;
  return desc;
}

}

bool Light2DPass::create(rhi::RenderDevice &device,
                         const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout lightLayout;
  lightLayout.pushConstantSize = sizeof(LightPushConstants);
  if (!this->lightColorShader.load(
          device, assetRoot + "/shaders/post/light2d.vert",
          assetRoot + "/shaders/post/light2d.frag", lightLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout shadowLayout;
  shadowLayout.pushConstantSize = sizeof(ShadowPushConstants);
  if (!this->lightShadowShader.load(
          device, assetRoot + "/shaders/post/light2d_shadow.vert",
          assetRoot + "/shaders/post/light2d_shadow.frag", shadowLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout ambientLayout;
  ambientLayout.textures = {{"uScene", 0}};
  ambientLayout.pushConstantSize = sizeof(AmbientPushConstants);
  if (!this->ambientShader.load(device, assetRoot + "/shaders/post/quad.vert",
                                assetRoot + "/shaders/post/light2d_ambient.frag",
                                ambientLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout blendLayout;
  blendLayout.textures = {{"uScene", 0}, {"uLight", 1}, {"uShadow", 2}};
  blendLayout.pushConstantSize = sizeof(BlendPushConstants);
  if (!this->lightBlendShader.load(
          device, assetRoot + "/shaders/post/quad.vert",
          assetRoot + "/shaders/post/light2d_blend.frag", blendLayout)) {
    this->destroy();
    return false;
  }

  if (!this->softBlendShader.load(
          device, assetRoot + "/shaders/post/quad.vert",
          assetRoot + "/shaders/post/light2d_blend_soft.frag", blendLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout resolveLayout;
  resolveLayout.textures = {{"uSource", 0}};
  if (!this->resolveShader.load(
          device, assetRoot + "/shaders/post/quad.vert",
          assetRoot + "/shaders/post/light2d_resolve.frag", resolveLayout)) {
    this->destroy();
    return false;
  }

  this->lightColorPipeline = device.createPipeline(makeFullscreenPipelineDesc(
      this->lightColorShader.getHandle(), rhi::TextureFormat::RGBA16F));

  rhi::PipelineDesc shadowDesc =
      makeFullscreenPipelineDesc(this->lightShadowShader.getHandle(),
                                 rhi::TextureFormat::RGBA16F);
  shadowDesc.topology = rhi::PrimitiveTopology::Triangles;
  this->lightShadowPipeline = device.createPipeline(shadowDesc);

  this->ambientPipeline = device.createPipeline(makeFullscreenPipelineDesc(
      this->ambientShader.getHandle(), rhi::TextureFormat::RGBA16F));

  this->lightBlendPipeline = device.createPipeline(makeFullscreenPipelineDesc(
      this->lightBlendShader.getHandle(), rhi::TextureFormat::RGBA16F));

  this->softBlendPipeline = device.createPipeline(makeFullscreenPipelineDesc(
      this->softBlendShader.getHandle(), rhi::TextureFormat::RGBA16F));

  this->resolvePipeline = device.createPipeline(makeFullscreenPipelineDesc(
      this->resolveShader.getHandle(), rhi::TextureFormat::RGBA8));

  const float quadVertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                                -1.0f, 1.0f,  1.0f, 1.0f};
  const rhi::BufferDesc quadDesc{sizeof(quadVertices), rhi::BufferUsage::Vertex,
                                 false};
  this->quadVertexBuffer = device.createBuffer(quadDesc, quadVertices);

  const rhi::BufferDesc shadowDescBuffer{
      static_cast<std::uint64_t>(MAX_SHADOW_VERTICES) * sizeof(Vec2),
      rhi::BufferUsage::Vertex, true};
  this->shadowVertexBuffer = device.createBuffer(shadowDescBuffer, nullptr);

  if (!this->lightColorPipeline || !this->lightShadowPipeline ||
      !this->ambientPipeline || !this->lightBlendPipeline ||
      !this->softBlendPipeline || !this->resolvePipeline ||
      !this->quadVertexBuffer || !this->shadowVertexBuffer) {
    this->destroy();
    return false;
  }

  return true;
}

void Light2DPass::destroy() {
  if (this->device != nullptr) {
    if (this->lightColorPipeline)
      this->device->destroyPipeline(this->lightColorPipeline);
    if (this->lightShadowPipeline)
      this->device->destroyPipeline(this->lightShadowPipeline);
    if (this->ambientPipeline)
      this->device->destroyPipeline(this->ambientPipeline);
    if (this->lightBlendPipeline)
      this->device->destroyPipeline(this->lightBlendPipeline);
    if (this->softBlendPipeline)
      this->device->destroyPipeline(this->softBlendPipeline);
    if (this->resolvePipeline)
      this->device->destroyPipeline(this->resolvePipeline);
    if (this->quadVertexBuffer)
      this->device->destroyBuffer(this->quadVertexBuffer);
    if (this->shadowVertexBuffer)
      this->device->destroyBuffer(this->shadowVertexBuffer);
  }

  this->lightColorShader.destroy();
  this->lightShadowShader.destroy();
  this->ambientShader.destroy();
  this->lightBlendShader.destroy();
  this->softBlendShader.destroy();
  this->resolveShader.destroy();

  this->device = nullptr;
  this->lightColorPipeline = {};
  this->lightShadowPipeline = {};
  this->ambientPipeline = {};
  this->lightBlendPipeline = {};
  this->softBlendPipeline = {};
  this->resolvePipeline = {};
  this->quadVertexBuffer = {};
  this->shadowVertexBuffer = {};
}

void Light2DPass::recordAmbient(rhi::CommandList &commandList,
                                const RenderTargetRef &scene,
                                const RenderTargetRef &target,
                                float darkness) const {
  if (!this->ambientPipeline || !target.handle || !scene.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->ambientPipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);
  commandList.bindTexture(0, scene.colorTexture);
  commandList.bindSampler(0, scene.sampler);
  const float params[4] = {darkness, 0.0f, 0.0f, 0.0f};
  commandList.setPushConstants(params, sizeof(params));
  commandList.draw(4);
  commandList.endRenderTarget();
}

void Light2DPass::recordLightColor(rhi::CommandList &commandList,
                                   const RenderTargetRef &target,
                                   const View2D &rasterView,
                                   const math::Vec2 &pixelSize,
                                   const PointLight2DData &light) const {
  if (!this->lightColorPipeline || !target.handle)
    return;

  const float scaleX = 1.0f / std::max(pixelSize.getX(), 0.000001f);
  const float scaleY = 1.0f / std::max(pixelSize.getY(), 0.000001f);

  const float centerX =
      (light.position.getX() - rasterView.position.getX()) * scaleX;
  const float centerY =
      (light.position.getY() - rasterView.position.getY()) * scaleY;

  LightPushConstants push{};
  push.rect[0] = centerX / static_cast<float>(target.width) * 2.0f - 1.0f;
  push.rect[1] = 1.0f - centerY / static_cast<float>(target.height) * 2.0f;
  push.rect[2] = light.endRadius * scaleX / static_cast<float>(target.width) * 2.0f;
  push.rect[3] = light.endRadius * scaleY / static_cast<float>(target.height) * 2.0f;
  push.params[0] = light.startRadius;
  push.params[1] = light.endRadius;
  push.params[2] = light.intensity;
  push.color[0] = light.color.r;
  push.color[1] = light.color.g;
  push.color[2] = light.color.b;
  push.color[3] = light.color.a;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->lightColorPipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);
  commandList.setPushConstants(&push, sizeof(push));
  commandList.draw(4);
  commandList.endRenderTarget();
}

void Light2DPass::recordLightShadow(
    rhi::CommandList &commandList, const RenderTargetRef &target,
    const View2D &rasterView, const math::Vec2 &pixelSize,
    const PointLight2DData &light,
    const std::vector<LightOccluderEdge> &occluders) const {
  if (!this->lightShadowPipeline || !target.handle)
    return;

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = 1.0f;
  clear.g = 1.0f;
  clear.b = 1.0f;
  clear.a = 1.0f;
  commandList.beginRenderTarget(target.handle, clear);

  if (!light.castShadows) {
    commandList.endRenderTarget();
    return;
  }

  const float scaleX = 1.0f / std::max(pixelSize.getX(), 0.000001f);
  const float scaleY = 1.0f / std::max(pixelSize.getY(), 0.000001f);

  std::vector<Vec2> vertices;
  vertices.reserve(occluders.size() * 6);

  for (const LightOccluderEdge &edge : occluders) {
    if (vertices.size() + 6 > static_cast<std::size_t>(MAX_SHADOW_VERTICES))
      break;

    const Vec2 a = edge.a;
    const Vec2 b = edge.b;
    const Vec2 ab = b - a;
    const Vec2 fromLight = light.position - a;
    const float abLengthSq = Vec2::dot(ab, ab);
    const float t =
        abLengthSq > 0.000001f
            ? std::clamp(Vec2::dot(fromLight, ab) / abLengthSq, 0.0f, 1.0f)
            : 0.0f;
    const Vec2 closest = a + ab * t;
    if ((closest - light.position).length() > light.endRadius)
      continue;

    const Vec2 da = a - light.position;
    const Vec2 db = b - light.position;
    const float lengthA = da.length();
    const float lengthB = db.length();
    if (lengthA <= 0.001f || lengthB <= 0.001f)
      continue;

    const float farDistance =
        std::max(light.endRadius * 2.0f,
                 std::max(lengthA, lengthB) * 1.25f);
    const Vec2 farA = light.position + da.normalized() * farDistance;
    const Vec2 farB = light.position + db.normalized() * farDistance;

    const auto toTarget = [&](const Vec2 &point) {
      return Vec2{(point.getX() - rasterView.position.getX()) * scaleX,
                  (point.getY() - rasterView.position.getY()) * scaleY};
    };

    const Vec2 targetA = toTarget(a);
    const Vec2 targetB = toTarget(b);
    const Vec2 targetFarA = toTarget(farA);
    const Vec2 targetFarB = toTarget(farB);

    vertices.push_back(targetA);
    vertices.push_back(targetB);
    vertices.push_back(targetFarB);
    vertices.push_back(targetA);
    vertices.push_back(targetFarB);
    vertices.push_back(targetFarA);
  }

  if (!vertices.empty()) {
    commandList.bindPipeline(this->lightShadowPipeline);
    const float resolution[4] = {static_cast<float>(target.width),
                                 static_cast<float>(target.height), 0.0f, 0.0f};
    commandList.setPushConstants(resolution, sizeof(resolution));
    commandList.updateBuffer(this->shadowVertexBuffer, 0, vertices.data(),
                             vertices.size() * sizeof(Vec2));
    commandList.bindVertexBuffer(this->shadowVertexBuffer);
    commandList.draw(static_cast<std::uint32_t>(vertices.size()));
  }

  commandList.endRenderTarget();
}

void Light2DPass::recordLightBlend(rhi::CommandList &commandList,
                                   const RenderTargetRef &scene,
                                   const RenderTargetRef &lightColor,
                                   const RenderTargetRef &lightShadow,
                                   const RenderTargetRef &target,
                                   const PointLight2DData &light) const {
  const rhi::PipelineHandle pipeline =
      light.shadowMode == LightShadowMode::Soft ? this->softBlendPipeline
                                                : this->lightBlendPipeline;
  if (!pipeline || !target.handle || !scene.colorTexture ||
      !lightColor.colorTexture || !lightShadow.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(pipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);
  commandList.bindTexture(0, scene.colorTexture);
  commandList.bindSampler(0, scene.sampler);
  commandList.bindTexture(1, lightColor.colorTexture);
  commandList.bindSampler(1, lightColor.sampler);
  commandList.bindTexture(2, lightShadow.colorTexture);
  commandList.bindSampler(2, lightShadow.sampler);

  const float params[4] = {
      static_cast<float>(static_cast<int>(light.blendMode)),
      1.0f / static_cast<float>(std::max(lightColor.width, 1)),
      1.0f / static_cast<float>(std::max(lightColor.height, 1)),
      0.0f};
  commandList.setPushConstants(params, sizeof(params));
  commandList.draw(4);
  commandList.endRenderTarget();
}

void Light2DPass::recordResolve(rhi::CommandList &commandList,
                                const RenderTargetRef &source,
                                const RenderTargetRef &target) const {
  if (!this->resolvePipeline || !target.handle || !source.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->resolvePipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);
  commandList.bindTexture(0, source.colorTexture);
  commandList.bindSampler(0, source.sampler);
  commandList.draw(4);
  commandList.endRenderTarget();
}

}
