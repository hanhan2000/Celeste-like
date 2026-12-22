#include "game/render/lighting/darkness_feature.h"

#include "engine/render/render_graph.h"
#include "engine/render/view_renderer.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "game/render/lighting/lighting_data.h"

#include <algorithm>
#include <memory>
#include <utility>

namespace celeste::game {

using namespace celeste::render;

namespace {

struct LightPushConstants {
  float rect[4];
  float params[4];
  float color[4];
};

struct ComposePushConstants {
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

class DarknessFeature::LightPass final : public RenderPass {
private:
  DarknessFeature *feature = nullptr;
  RenderGraph::TextureHandle target;
  ViewRaster raster;
  std::shared_ptr<const LightingData> data;

public:
  LightPass(DarknessFeature &feature, RenderGraph::TextureHandle target,
            const ViewRaster &raster,
            std::shared_ptr<const LightingData> data)
      : feature(&feature),
        target(target),
        raster(raster),
        data(std::move(data)) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->feature->recordLightMap(
        context.getCommandList(), context.getTarget(this->target),
        this->raster, *this->data);
  }
};

class DarknessFeature::ComposePass final : public RenderPass {
private:
  DarknessFeature *feature = nullptr;
  RenderGraph::TextureHandle scene;
  RenderGraph::TextureHandle lightMap;
  RenderGraph::TextureHandle target;
  std::shared_ptr<const LightingData> data;

public:
  ComposePass(DarknessFeature &feature, RenderGraph::TextureHandle scene,
              RenderGraph::TextureHandle lightMap,
              RenderGraph::TextureHandle target,
              std::shared_ptr<const LightingData> data)
      : feature(&feature),
        scene(scene),
        lightMap(lightMap),
        target(target),
        data(std::move(data)) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->scene, rhi::ResourceState::ShaderRead);
    builder.read(this->lightMap, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->feature->recordCompose(
        context.getCommandList(), context.getTarget(this->scene),
        context.getTarget(this->lightMap), context.getTarget(this->target),
        *this->data);
  }
};

DarknessFeature::~DarknessFeature() { this->destroy(); }

bool DarknessFeature::create(RenderFeatureInit &init) {
  this->destroy();
  this->device = &init.device;

  ShaderLayout lightLayout;
  lightLayout.pushConstantSize = sizeof(LightPushConstants);
  if (!this->lightShader.load(
          init.device, init.assetRoot + "/shaders/game/darkness_light.vert",
          init.assetRoot + "/shaders/game/darkness_light.frag",
          lightLayout)) {
    this->destroy();
    return false;
  }

  ShaderLayout composeLayout;
  composeLayout.textures = {{"uScene", 0}, {"uLight", 1}};
  composeLayout.pushConstantSize = sizeof(ComposePushConstants);
  if (!this->composeShader.load(
          init.device, init.assetRoot + "/shaders/post/quad.vert",
          init.assetRoot + "/shaders/game/darkness_compose.frag",
          composeLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc lightDesc = makeFullscreenPipelineDesc(
      this->lightShader.getHandle(), rhi::TextureFormat::RGBA16F);
  lightDesc.blend = rhi::BlendMode::Additive;
  this->lightPipeline = init.device.createPipeline(lightDesc);
  this->composePipeline = init.device.createPipeline(
      makeFullscreenPipelineDesc(this->composeShader.getHandle(),
                                 rhi::TextureFormat::RGBA8));

  const float quadVertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                                -1.0f, 1.0f,  1.0f, 1.0f};
  const rhi::BufferDesc quadDesc{sizeof(quadVertices), rhi::BufferUsage::Vertex,
                                 false};
  this->quadVertexBuffer = init.device.createBuffer(quadDesc, quadVertices);

  if (!this->lightPipeline || !this->composePipeline ||
      !this->quadVertexBuffer) {
    this->destroy();
    return false;
  }

  return true;
}

void DarknessFeature::destroy() {
  if (this->device != nullptr) {
    if (this->lightPipeline)
      this->device->destroyPipeline(this->lightPipeline);
    if (this->composePipeline)
      this->device->destroyPipeline(this->composePipeline);
    if (this->quadVertexBuffer)
      this->device->destroyBuffer(this->quadVertexBuffer);
  }

  this->lightShader.destroy();
  this->composeShader.destroy();

  this->device = nullptr;
  this->lightPipeline = {};
  this->composePipeline = {};
  this->quadVertexBuffer = {};
}

void DarknessFeature::recordLightMap(rhi::CommandList &commandList,
                                     const RenderTargetRef &target,
                                     const ViewRaster &raster,
                                     const LightingData &data) const {
  if (!this->lightPipeline || !target.handle)
    return;

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = clear.g = clear.b = clear.a = 0.0f;
  commandList.beginRenderTarget(target.handle, clear);
  commandList.bindPipeline(this->lightPipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);

  const float scaleX = 1.0f / std::max(raster.pixelSize.getX(), 0.000001f);
  const float scaleY = 1.0f / std::max(raster.pixelSize.getY(), 0.000001f);

  for (const LightSource &light : data.lights) {
    if (light.intensity <= 0.0f || light.color.a <= 0.0f ||
        light.endRadius <= 0.0f)
      continue;

    const float centerX =
        (light.position.getX() - raster.rasterView.position.getX()) * scaleX;
    const float centerY =
        (light.position.getY() - raster.rasterView.position.getY()) * scaleY;

    LightPushConstants push{};
    push.rect[0] =
        centerX / static_cast<float>(target.width) * 2.0f - 1.0f;
    push.rect[1] =
        1.0f - centerY / static_cast<float>(target.height) * 2.0f;
    push.rect[2] =
        light.endRadius * scaleX / static_cast<float>(target.width) * 2.0f;
    push.rect[3] =
        light.endRadius * scaleY / static_cast<float>(target.height) * 2.0f;
    push.params[0] = light.startRadius;
    push.params[1] = light.endRadius;
    push.params[2] = light.intensity;
    push.color[0] = light.color.r;
    push.color[1] = light.color.g;
    push.color[2] = light.color.b;
    push.color[3] = light.color.a;

    commandList.setPushConstants(&push, sizeof(push));
    commandList.draw(4);
  }

  commandList.endRenderTarget();
}

void DarknessFeature::recordCompose(rhi::CommandList &commandList,
                                    const RenderTargetRef &scene,
                                    const RenderTargetRef &lightMap,
                                    const RenderTargetRef &target,
                                    const LightingData &data) const {
  if (!this->composePipeline || !target.handle || !scene.colorTexture ||
      !lightMap.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->composePipeline);
  commandList.bindVertexBuffer(this->quadVertexBuffer);
  commandList.bindTexture(0, scene.colorTexture);
  commandList.bindSampler(0, scene.sampler);
  commandList.bindTexture(1, lightMap.colorTexture);
  commandList.bindSampler(1, lightMap.sampler);

  const float params[4] = {data.darkness, 0.0f, 0.0f, 0.0f};
  commandList.setPushConstants(params, sizeof(params));
  commandList.draw(4);
  commandList.endRenderTarget();
}

void DarknessFeature::addPasses(RenderFeatureContext &context) {
  if (context.layer == nullptr || this->device == nullptr)
    return;

  const std::shared_ptr<const LightingData> data =
      std::dynamic_pointer_cast<const LightingData>(context.layer->data);
  if (data == nullptr || (data->darkness <= 0.0f && data->lights.empty()))
    return;

  RenderViewContext &render = context.render;
  if (render.width <= 0 || render.height <= 0)
    return;

  const RenderGraph::TextureHandle lightMap =
      render.graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA16F,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = true,
      });
  render.graph.addPass(
      "DarknessLightMap",
      std::make_unique<LightPass>(*this, lightMap, render.raster, data));

  const RenderGraph::TextureHandle target =
      render.graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA8,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = render.linearOutput,
      });
  render.graph.addPass(
      "DarknessCompose",
      std::make_unique<ComposePass>(*this, context.color, lightMap, target,
                                    data));
  context.color = target;
}

}
