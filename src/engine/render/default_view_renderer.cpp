#include "engine/render/default_view_renderer.h"

#include "engine/render/fullscreen_effect_runner.h"
#include "engine/render/render_feature.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_resource_manager.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <utility>

namespace celeste::render {

namespace {

RenderGraph::TextureDesc colorTargetDesc(int width, int height,
                                         bool linear) {
  return RenderGraph::TextureDesc{
      .width = width,
      .height = height,
      .format = RenderTargetFormat::RGBA8,
      .color = true,
      .depth = false,
      .depthSampled = false,
      .linear = linear,
  };
}

RenderGraph::TextureDesc hdrTargetDesc(int width, int height) {
  return RenderGraph::TextureDesc{
      .width = width,
      .height = height,
      .format = RenderTargetFormat::RGBA16F,
      .color = true,
      .depth = false,
      .depthSampled = false,
      .linear = true,
  };
}

class ViewBackgroundPass final : public RenderPass {
private:
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;

public:
  ViewBackgroundPass(RenderGraph::TextureHandle target,
                     std::size_t viewIndex, std::size_t groupIndex)
      : target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const RenderGroupPacket &group =
        view.groups[this->groupIndex];
    const math::Vec4 &background = group.presentation.background;
    const RenderTargetRef &target = context.getTarget(this->target);
    rhi::CommandList &commandList = context.getCommandList();

    rhi::ClearDesc clear;
    clear.color = true;
    // 组目标按预乘 alpha 保存。
    clear.r = background.x * background.w;
    clear.g = background.y * background.w;
    clear.b = background.z * background.w;
    clear.a = background.w;
    commandList.beginRenderTarget(target.handle, clear);
    commandList.endRenderTarget();
  }
};

class Shadow3DPass final : public RenderPass {
private:
  Renderer3D *renderer3D = nullptr;
  std::shared_ptr<Renderer3D::FrameData> frame;
  RenderGraph::TextureHandle target;

public:
  Shadow3DPass(Renderer3D &renderer3D,
               std::shared_ptr<Renderer3D::FrameData> frame,
               RenderGraph::TextureHandle target)
      : renderer3D(&renderer3D),
        frame(std::move(frame)),
        target(target) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::DepthWrite);
  }

  void execute(RenderPassContext &context) override {
    this->renderer3D->recordShadowPass(context.getCommandList(),
                                       *this->frame,
                                       context.getTarget(this->target));
  }
};

class Forward3DPass final : public RenderPass {
private:
  Renderer3D *renderer3D = nullptr;
  const RenderResourceManager *resourceManager = nullptr;
  std::shared_ptr<Renderer3D::FrameData> frame;
  RenderGraph::TextureHandle scene;
  RenderGraph::TextureHandle shadow;

public:
  Forward3DPass(Renderer3D &renderer3D,
                const RenderResourceManager &resourceManager,
                std::shared_ptr<Renderer3D::FrameData> frame,
                RenderGraph::TextureHandle scene,
                RenderGraph::TextureHandle shadow)
      : renderer3D(&renderer3D),
        resourceManager(&resourceManager),
        frame(std::move(frame)),
        scene(scene),
        shadow(shadow) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->scene, rhi::ResourceState::RenderTarget);
    if (this->shadow)
      builder.read(this->shadow, rhi::ResourceState::ShaderRead);
  }

  void execute(RenderPassContext &context) override {
    const RenderTargetRef *shadowTarget =
        this->shadow ? &context.getTarget(this->shadow) : nullptr;
    this->renderer3D->recordForwardPass(
        context.getCommandList(), *this->frame,
        context.getTarget(this->scene), shadowTarget, *this->resourceManager);
  }
};

class BlurRenderPass final : public RenderPass {
private:
  BlurPass *blurPass = nullptr;
  RenderGraph::TextureHandle source;
  RenderGraph::TextureHandle target;
  bool horizontal = true;

public:
  BlurRenderPass(BlurPass &blurPass, RenderGraph::TextureHandle source,
                 RenderGraph::TextureHandle target, bool horizontal)
      : blurPass(&blurPass),
        source(source),
        target(target),
        horizontal(horizontal) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->source, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->blurPass->record(context.getCommandList(),
                           context.getTarget(this->source),
                           context.getTarget(this->target),
                           this->horizontal);
  }
};

class Scene3DCompositePass final : public RenderPass {
private:
  CompositePass *compositePass = nullptr;
  RenderGraph::TextureHandle target;
  RenderGraph::TextureHandle scene;
  RenderGraph::TextureHandle glow;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;

public:
  Scene3DCompositePass(CompositePass &compositePass,
                       RenderGraph::TextureHandle target,
                       RenderGraph::TextureHandle scene,
                       RenderGraph::TextureHandle glow,
                       std::size_t viewIndex, std::size_t groupIndex,
                       std::size_t layerIndex)
      : compositePass(&compositePass),
        target(target),
        scene(scene),
        glow(glow),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->scene, rhi::ResourceState::ShaderRead);
    if (this->glow)
      builder.read(this->glow, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const RenderGroupPacket &group =
        view.groups[this->groupIndex];
    const ViewLayerPacket &layer = group.layers[this->layerIndex];
    const math::Vec4 &background = group.presentation.background;
    const RenderTargetRef *glow =
        this->glow ? &context.getTarget(this->glow) : nullptr;
    this->compositePass->record(
        context.getCommandList(), context.getTarget(this->target),
        &context.getTarget(this->scene), nullptr, glow,
        math::Vec3{background.x, background.y, background.z},
        layer.postProcess);
  }
};

class Layer2DRenderPass final : public RenderPass {
private:
  Renderer2D *renderer2D = nullptr;
  const RenderResourceManager *resourceManager = nullptr;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;
  std::uint32_t frameSlot = 0;
  ViewRaster raster;

public:
  Layer2DRenderPass(Renderer2D &renderer2D,
                    const RenderResourceManager &resourceManager,
                    RenderGraph::TextureHandle target,
                    std::size_t viewIndex, std::size_t groupIndex,
                    std::size_t layerIndex, std::uint32_t frameSlot,
                    const ViewRaster &raster)
      : renderer2D(&renderer2D),
        resourceManager(&resourceManager),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex),
        frameSlot(frameSlot),
        raster(raster) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const RenderGroupPacket &group =
        view.groups[this->groupIndex];
    const ViewLayerPacket &layer = group.layers[this->layerIndex];
    const RenderTargetRef &target = context.getTarget(this->target);
    rhi::CommandList &commandList = context.getCommandList();

    rhi::ClearDesc clear;
    clear.color = true;
    clear.r = 0.0f;
    clear.g = 0.0f;
    clear.b = 0.0f;
    clear.a = 0.0f;
    commandList.beginRenderTarget(target.handle, clear);

    const PixelRect baseRect{
        0.0f, 0.0f, static_cast<float>(this->raster.baseWidth),
        static_cast<float>(this->raster.baseHeight)};
    const PixelRect targetRect{
        0.0f, 0.0f, static_cast<float>(this->raster.targetWidth),
        static_cast<float>(this->raster.targetHeight)};
    CanvasRenderContext renderContext =
        makeCanvasRenderContext(this->raster.rasterView, baseRect, false);
    renderContext.clipRect = targetRect;
    this->renderer2D->recordDisplayList(
        commandList, *this->resourceManager, layer.canvas, renderContext,
        this->raster.targetWidth, this->raster.targetHeight, this->frameSlot);
    commandList.endRenderTarget();
  }
};

class Light2DAmbientPass final : public RenderPass {
private:
  Light2DPass *light2DPass = nullptr;
  RenderGraph::TextureHandle source;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;

public:
  Light2DAmbientPass(Light2DPass &light2DPass,
                     RenderGraph::TextureHandle source,
                     RenderGraph::TextureHandle target,
                     std::size_t viewIndex, std::size_t groupIndex,
                     std::size_t layerIndex)
      : light2DPass(&light2DPass),
        source(source),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->source, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewLayerPacket &layer =
        context.getFramePacket()
            .views[this->viewIndex]
            .groups[this->groupIndex]
            .layers[this->layerIndex];
    this->light2DPass->recordAmbient(
        context.getCommandList(), context.getTarget(this->source),
        context.getTarget(this->target), layer.lighting2D.darkness);
  }
};

class Light2DColorPass final : public RenderPass {
private:
  Light2DPass *light2DPass = nullptr;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;
  std::size_t lightIndex = 0;
  ViewRaster raster;

public:
  Light2DColorPass(Light2DPass &light2DPass,
                   RenderGraph::TextureHandle target,
                   std::size_t viewIndex, std::size_t groupIndex,
                   std::size_t layerIndex, std::size_t lightIndex,
                   const ViewRaster &raster)
      : light2DPass(&light2DPass),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex),
        lightIndex(lightIndex),
        raster(raster) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const ViewLayerPacket &layer =
        view.groups[this->groupIndex].layers[this->layerIndex];
    this->light2DPass->recordLightColor(
        context.getCommandList(), context.getTarget(this->target),
        this->raster.rasterView, this->raster.pixelSize,
        layer.lighting2D.lights[this->lightIndex]);
  }
};

class Light2DShadowPass final : public RenderPass {
private:
  Light2DPass *light2DPass = nullptr;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;
  std::size_t lightIndex = 0;
  ViewRaster raster;

public:
  Light2DShadowPass(Light2DPass &light2DPass,
                    RenderGraph::TextureHandle target,
                    std::size_t viewIndex, std::size_t groupIndex,
                    std::size_t layerIndex, std::size_t lightIndex,
                    const ViewRaster &raster)
      : light2DPass(&light2DPass),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex),
        lightIndex(lightIndex),
        raster(raster) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const ViewLayerPacket &layer =
        view.groups[this->groupIndex].layers[this->layerIndex];
    this->light2DPass->recordLightShadow(
        context.getCommandList(), context.getTarget(this->target),
        this->raster.rasterView, this->raster.pixelSize,
        layer.lighting2D.lights[this->lightIndex],
        layer.lighting2D.occluderEdges);
  }
};

class Light2DBlendPass final : public RenderPass {
private:
  Light2DPass *light2DPass = nullptr;
  RenderGraph::TextureHandle scene;
  RenderGraph::TextureHandle lightColor;
  RenderGraph::TextureHandle lightShadow;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;
  std::size_t lightIndex = 0;

public:
  Light2DBlendPass(Light2DPass &light2DPass,
                   RenderGraph::TextureHandle scene,
                   RenderGraph::TextureHandle lightColor,
                   RenderGraph::TextureHandle lightShadow,
                   RenderGraph::TextureHandle target,
                   std::size_t viewIndex, std::size_t groupIndex,
                   std::size_t layerIndex, std::size_t lightIndex)
      : light2DPass(&light2DPass),
        scene(scene),
        lightColor(lightColor),
        lightShadow(lightShadow),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex),
        lightIndex(lightIndex) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->scene, rhi::ResourceState::ShaderRead);
    builder.read(this->lightColor, rhi::ResourceState::ShaderRead);
    builder.read(this->lightShadow, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewLayerPacket &layer =
        context.getFramePacket()
            .views[this->viewIndex]
            .groups[this->groupIndex]
            .layers[this->layerIndex];
    this->light2DPass->recordLightBlend(
        context.getCommandList(), context.getTarget(this->scene),
        context.getTarget(this->lightColor),
        context.getTarget(this->lightShadow), context.getTarget(this->target),
        layer.lighting2D.lights[this->lightIndex]);
  }
};

class Light2DResolvePass final : public RenderPass {
private:
  Light2DPass *light2DPass = nullptr;
  RenderGraph::TextureHandle source;
  RenderGraph::TextureHandle target;

public:
  Light2DResolvePass(Light2DPass &light2DPass,
                     RenderGraph::TextureHandle source,
                     RenderGraph::TextureHandle target)
      : light2DPass(&light2DPass), source(source), target(target) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->source, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->light2DPass->recordResolve(
        context.getCommandList(), context.getTarget(this->source),
        context.getTarget(this->target));
  }
};

class DisplacementMapPass final : public RenderPass {
private:
  ScreenDistortionPass *distortionPass = nullptr;
  RenderGraph::TextureHandle target;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  std::size_t layerIndex = 0;
  ViewRaster raster;

public:
  DisplacementMapPass(ScreenDistortionPass &distortionPass,
                      RenderGraph::TextureHandle target,
                      std::size_t viewIndex, std::size_t groupIndex,
                      std::size_t layerIndex, const ViewRaster &raster)
      : distortionPass(&distortionPass),
        target(target),
        viewIndex(viewIndex),
        groupIndex(groupIndex),
        layerIndex(layerIndex),
        raster(raster) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const ViewPacket &view =
        context.getFramePacket().views[this->viewIndex];
    const ViewLayerPacket &layer =
        view.groups[this->groupIndex].layers[this->layerIndex];
    this->distortionPass->recordDisplacement(
        context.getCommandList(), context.getTarget(this->target),
        this->raster.rasterView, this->raster.pixelSize,
        layer.postProcess.distortionBursts);
  }
};

class ScreenDistortionRenderPass final : public RenderPass {
private:
  ScreenDistortionPass *distortionPass = nullptr;
  RenderGraph::TextureHandle scene;
  RenderGraph::TextureHandle displacement;
  RenderGraph::TextureHandle target;

public:
  ScreenDistortionRenderPass(ScreenDistortionPass &distortionPass,
                             RenderGraph::TextureHandle scene,
                             RenderGraph::TextureHandle displacement,
                             RenderGraph::TextureHandle target)
      : distortionPass(&distortionPass),
        scene(scene),
        displacement(displacement),
        target(target) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->scene, rhi::ResourceState::ShaderRead);
    builder.read(this->displacement, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->distortionPass->recordDistort(
        context.getCommandList(), context.getTarget(this->scene),
        context.getTarget(this->displacement), context.getTarget(this->target));
  }
};

class LayerCompositeRenderPass final : public RenderPass {
private:
  LayerCompositePass *compositePass = nullptr;
  RenderGraph::TextureHandle base;
  RenderGraph::TextureHandle layer;
  RenderGraph::TextureHandle target;

public:
  LayerCompositeRenderPass(LayerCompositePass &compositePass,
                           RenderGraph::TextureHandle base,
                           RenderGraph::TextureHandle layer,
                           RenderGraph::TextureHandle target)
      : compositePass(&compositePass),
        base(base),
        layer(layer),
        target(target) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    builder.read(this->base, rhi::ResourceState::ShaderRead);
    builder.read(this->layer, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    this->compositePass->record(context.getCommandList(),
                                context.getTarget(this->base),
                                context.getTarget(this->layer),
                                context.getTarget(this->target));
  }
};

}

DefaultViewRenderer::DefaultViewRenderer(ViewRendererDesc desc)
    : desc(std::move(desc)) {}

DefaultViewRenderer::~DefaultViewRenderer() { this->destroy(); }

bool DefaultViewRenderer::create(ViewRendererInit &init) {
  this->destroy();

  if (!this->compositePass.create(init.device, init.assetRoot) ||
      !this->blurPass.create(init.device, init.assetRoot) ||
      !this->screenDistortionPass.create(init.device, init.assetRoot) ||
      !this->light2DPass.create(init.device, init.assetRoot) ||
      !this->layerCompositePass.create(init.device, init.assetRoot)) {
    this->destroy();
    return false;
  }

  for (ViewRendererFeatureDesc &featureDesc : this->desc.features) {
    if (!featureDesc.factory) {
      std::fprintf(stderr, "ViewRenderer: feature 工厂为空\n");
      this->destroy();
      return false;
    }

    std::unique_ptr<RenderFeature> feature = featureDesc.factory();
    if (feature == nullptr) {
      std::fprintf(stderr, "ViewRenderer: feature 创建失败\n");
      this->destroy();
      return false;
    }

    RenderFeatureInit featureInit{init.device, init.assetRoot};
    if (!feature->create(featureInit)) {
      feature->destroy();
      std::fprintf(stderr, "ViewRenderer: feature 初始化失败\n");
      this->destroy();
      return false;
    }

    this->features.push_back(
        FeatureEntry{featureDesc.stage, std::move(feature)});
  }
  return true;
}

void DefaultViewRenderer::destroy() {
  for (FeatureEntry &feature : this->features) {
    if (feature.feature != nullptr)
      feature.feature->destroy();
  }
  this->features.clear();

  this->layerCompositePass.destroy();
  this->light2DPass.destroy();
  this->screenDistortionPass.destroy();
  this->blurPass.destroy();
  this->compositePass.destroy();
}

void DefaultViewRenderer::applyFeatures(
    RenderFeatureStage stage, RenderViewContext &context,
    const ViewLayerPacket *layer, std::size_t layerIndex,
    RenderGraph::TextureHandle &color, const RenderResources &resources) {
  for (FeatureEntry &entry : this->features) {
    if (entry.stage != stage || entry.feature == nullptr)
      continue;

    RenderFeatureContext featureContext{
        .render = context,
        .layer = layer,
        .layerIndex = layerIndex,
        .color = color,
        .resources = resources,
    };
    entry.feature->addPasses(featureContext);
  }
}

RenderGraph::TextureHandle
DefaultViewRenderer::renderView(RenderViewContext &context) {
  RenderGraph &graph = context.graph;
  const ViewPacket &view = context.view;
  const RenderGroupPacket &group = context.group;
  const int width = context.width;
  const int height = context.height;
  const bool linearOutput = context.linearOutput;

  RenderGraph::TextureHandle composed =
      graph.createTexture(colorTargetDesc(width, height, linearOutput));
  graph.addPass(
      "ViewBackground",
      std::make_unique<ViewBackgroundPass>(
          composed, context.viewIndex, context.groupIndex));

  std::shared_ptr<Renderer3D::FrameData> frame3D;
  bool frame3DPrepared = false;

  for (std::size_t layerIndex = 0; layerIndex < group.layers.size();
       ++layerIndex) {
    const ViewLayerPacket &layer = group.layers[layerIndex];
    RenderResources resources;
    RenderGraph::TextureHandle color;

    if (layer.scene3D) {
      if (!frame3DPrepared) {
        frame3D = std::make_shared<Renderer3D::FrameData>();
        context.renderer3D.prepareFrame(view, group, context.world,
                                        context.resourceManager,
                                        context.frameSlot, *frame3D);
        frame3DPrepared = true;
      }

      const RenderGraph::TextureHandle scene3D = graph.createTexture(
          RenderGraph::TextureDesc{
              .width = width,
              .height = height,
              .format = RenderTargetFormat::RGBA16F,
              .color = true,
              .depth = true,
              .depthSampled = false,
              .linear = true,
          });

      RenderGraph::TextureHandle shadowMap;
      if (frame3D->shadowEnabled) {
        shadowMap = graph.createTexture(RenderGraph::TextureDesc{
            .width = 2048,
            .height = 2048,
            .format = RenderTargetFormat::Depth24,
            .color = false,
            .depth = true,
            .depthSampled = true,
            .linear = false,
        });
        graph.addPass("Shadow3D",
                      std::make_unique<Shadow3DPass>(
                          context.renderer3D, frame3D, shadowMap));
      }

      graph.addPass("Forward3D",
                    std::make_unique<Forward3DPass>(
                        context.renderer3D, context.resourceManager, frame3D,
                        scene3D, shadowMap));

      RenderGraph::TextureHandle glow;
      if (layer.postProcess.glowEnabled &&
          layer.postProcess.glowStrength > 0.0f) {
        const int blurWidth = std::max(1, width / 2);
        const int blurHeight = std::max(1, height / 2);
        const RenderGraph::TextureHandle blurA =
            graph.createTexture(hdrTargetDesc(blurWidth, blurHeight));
        glow = graph.createTexture(hdrTargetDesc(blurWidth, blurHeight));

        graph.addPass("BlurH", std::make_unique<BlurRenderPass>(
                                   this->blurPass, scene3D, blurA, true));
        graph.addPass("BlurV", std::make_unique<BlurRenderPass>(
                                   this->blurPass, blurA, glow, false));
      }

      color = scene3D;
      resources.scene = scene3D;
      resources.sceneHasDepth = true;
      resources.shadow = shadowMap;
      resources.glow = glow;

      this->applyFeatures(RenderFeatureStage::AfterScene, context, &layer,
                          layerIndex, color, resources);

      const RenderGraph::TextureHandle layerTarget =
          graph.createTexture(colorTargetDesc(width, height, linearOutput));
      graph.addPass("Scene3DComposite",
                    std::make_unique<Scene3DCompositePass>(
                        this->compositePass, layerTarget, color, glow,
                        context.viewIndex, context.groupIndex, layerIndex));
      color = layerTarget;
      resources.layerColor = color;
    } else {
      if (layer.canvas.empty())
        continue;

      const RenderGraph::TextureHandle layerTarget =
          graph.createTexture(colorTargetDesc(width, height, linearOutput));
      graph.addPass("Layer2D",
                    std::make_unique<Layer2DRenderPass>(
                        context.renderer2D, context.resourceManager,
                        layerTarget, context.viewIndex, context.groupIndex,
                        layerIndex, context.frameSlot, context.raster));
      color = layerTarget;
      resources.scene = layerTarget;

      this->applyFeatures(RenderFeatureStage::AfterScene, context, &layer,
                          layerIndex, color, resources);
    }

    if (!layer.scene3D &&
        (layer.lighting2D.darkness > 0.0f ||
         !layer.lighting2D.lights.empty())) {
      const RenderGraph::TextureHandle litA =
          graph.createTexture(hdrTargetDesc(width, height));
      const RenderGraph::TextureHandle litB =
          graph.createTexture(hdrTargetDesc(width, height));

      graph.addPass("Light2DAmbient",
                    std::make_unique<Light2DAmbientPass>(
                        this->light2DPass, color, litA, context.viewIndex,
                        context.groupIndex, layerIndex));

      RenderGraph::TextureHandle litRead = litA;
      RenderGraph::TextureHandle litWrite = litB;

      for (std::size_t lightIndex = 0;
           lightIndex < layer.lighting2D.lights.size(); ++lightIndex) {
        const RenderGraph::TextureHandle lightColor =
            graph.createTexture(hdrTargetDesc(width, height));
        const RenderGraph::TextureHandle lightShadow =
            graph.createTexture(hdrTargetDesc(width, height));

        graph.addPass("Light2DColor",
                      std::make_unique<Light2DColorPass>(
                          this->light2DPass, lightColor, context.viewIndex,
                          context.groupIndex, layerIndex, lightIndex,
                          context.raster));
        graph.addPass("Light2DShadow",
                      std::make_unique<Light2DShadowPass>(
                          this->light2DPass, lightShadow, context.viewIndex,
                          context.groupIndex, layerIndex, lightIndex,
                          context.raster));
        graph.addPass("Light2DBlend",
                      std::make_unique<Light2DBlendPass>(
                          this->light2DPass, litRead, lightColor, lightShadow,
                          litWrite, context.viewIndex, context.groupIndex,
                          layerIndex, lightIndex));

        std::swap(litRead, litWrite);
      }

      resources.lighting = litRead;

      const RenderGraph::TextureHandle resolved =
          graph.createTexture(colorTargetDesc(width, height, linearOutput));
      graph.addPass("Light2DResolve",
                    std::make_unique<Light2DResolvePass>(
                        this->light2DPass, litRead, resolved));
      color = resolved;
    }

    resources.layerColor = color;
    this->applyFeatures(RenderFeatureStage::AfterLighting, context, &layer,
                        layerIndex, color, resources);
    resources.layerColor = color;

    if (!layer.postProcess.distortionBursts.empty()) {
      const RenderGraph::TextureHandle displacement =
          graph.createTexture(RenderGraph::TextureDesc{
              .width = width,
              .height = height,
              .format = RenderTargetFormat::RGBA8,
              .color = true,
              .depth = false,
              .depthSampled = false,
              .linear = false,
          });
        graph.addPass("DisplacementMap",
                    std::make_unique<DisplacementMapPass>(
                        this->screenDistortionPass, displacement,
                        context.viewIndex, context.groupIndex, layerIndex,
                        context.raster));

      const RenderGraph::TextureHandle distorted =
          graph.createTexture(colorTargetDesc(width, height, linearOutput));
      graph.addPass("ScreenDistortion",
                    std::make_unique<ScreenDistortionRenderPass>(
                        this->screenDistortionPass, color, displacement,
                        distorted));
      color = distorted;
      resources.layerColor = color;
    }

    this->applyFeatures(RenderFeatureStage::AfterLayer, context, &layer,
                        layerIndex, color, resources);
    resources.layerColor = color;

    const RenderGraph::TextureHandle next =
        graph.createTexture(colorTargetDesc(width, height, linearOutput));
    graph.addPass("LayerComposite",
                  std::make_unique<LayerCompositeRenderPass>(
                      this->layerCompositePass, composed, color, next));
    composed = next;
  }

  RenderResources viewResources;
  viewResources.viewColor = composed;

  RenderGraph::TextureHandle color = composed;
  this->applyFeatures(RenderFeatureStage::AfterView, context, nullptr, 0,
                      color, viewResources);
  viewResources.viewColor = color;

  if (!group.effects.empty()) {
    color = context.fullscreenEffects.apply(context, color, group.effects,
                                            viewResources);
    viewResources.viewColor = color;
  }

  this->applyFeatures(RenderFeatureStage::AfterViewEffects, context, nullptr,
                      0, color, viewResources);
  return color;
}

}
