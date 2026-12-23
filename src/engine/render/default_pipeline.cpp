#include "engine/render/default_pipeline.h"

#include "engine/render/render_frame.h"
#include "engine/render/render_resource_manager.h"
#include "engine/render/render_view.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/view_raster.h"
#include "engine/render/view_renderer.h"
#include "engine/render/viewport.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

namespace celeste::render {

namespace {

class OutputRenderPass final : public RenderPass {
private:
  RenderGraph::TextureHandle output;
  std::vector<PresentLayer> presentLayers;
  std::vector<PixelRect> viewPresentRects;
  Renderer2D *renderer2D = nullptr;
  const RenderResourceManager *resourceManager = nullptr;
  std::uint32_t frameSlot = 0;
  int outputWidth = 0;
  int outputHeight = 0;

public:
  OutputRenderPass(RenderGraph::TextureHandle output,
                   std::vector<PresentLayer> presentLayers,
                   std::vector<PixelRect> viewPresentRects,
                   Renderer2D &renderer2D,
                   const RenderResourceManager &resourceManager,
                   std::uint32_t frameSlot, int outputWidth,
                   int outputHeight)
      : output(output),
        presentLayers(std::move(presentLayers)),
        viewPresentRects(std::move(viewPresentRects)),
        renderer2D(&renderer2D),
        resourceManager(&resourceManager),
        frameSlot(frameSlot),
        outputWidth(outputWidth),
        outputHeight(outputHeight) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    for (const PresentLayer &layer : this->presentLayers) {
      if (layer.color)
        builder.read(layer.color, rhi::ResourceState::ShaderRead);
    }
    builder.write(this->output, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    const RenderFramePacket &framePacket = context.getFramePacket();
    rhi::CommandList &commandList = context.getCommandList();
    const RenderTargetRef &out = context.getTarget(this->output);
    if (!out.handle || out.width <= 0 || out.height <= 0)
      return;

    rhi::RenderPassDesc passDesc;
    passDesc.target = out.handle;
    passDesc.colorLoad = rhi::LoadOp::Clear;
    passDesc.colorStore = rhi::StoreOp::Store;
    passDesc.colorClear = rhi::ClearColor{
        framePacket.clearColor.x, framePacket.clearColor.y,
        framePacket.clearColor.z, 1.0f};
    commandList.beginRenderPass(passDesc);

    for (const PresentLayer &layer : this->presentLayers) {
      if (!layer.color || layer.targetWidth <= 0 || layer.targetHeight <= 0)
        continue;

      const RenderTargetRef &source =
          context.getTarget(layer.color);
      const PixelRect &destination = layer.present.destination;
      const PixelRect &sourceRect = layer.present.source;
      if (destination.width <= 0.0f || destination.height <= 0.0f)
        continue;

      const float invWidth = 1.0f / static_cast<float>(layer.targetWidth);
      const float invHeight = 1.0f / static_cast<float>(layer.targetHeight);
      const float u0 = sourceRect.x * invWidth;
      const float u1 = (sourceRect.x + sourceRect.width) * invWidth;
      const float v0 = 1.0f - sourceRect.y * invHeight;
      const float v1 =
          1.0f - (sourceRect.y + sourceRect.height) * invHeight;

      this->renderer2D->recordTargetRegion(
          commandList, context.getDescriptorSets(), source, destination, u0, v0,
          u1, v1, out.width, out.height, this->frameSlot,
          rhi::BlendMode::PremultipliedAlpha);
    }

    const PixelRect outputRect{
        0.0f, 0.0f, static_cast<float>(this->outputWidth),
        static_cast<float>(this->outputHeight)};
    for (const CanvasLayerPacket &layer : framePacket.layers) {
      if (!layer.visible || layer.displayList.empty())
        continue;

      const PixelRect *layout = nullptr;
      if (layer.layoutView >= 0 &&
          static_cast<std::size_t>(layer.layoutView) <
              this->viewPresentRects.size()) {
        layout = &this->viewPresentRects[
            static_cast<std::size_t>(layer.layoutView)];
      }

      const PixelRect destination =
          layout != nullptr
              ? getPresentRect(layer.viewport, *layout)
              : getPresentRect(layer.viewport, outputRect);
      if (destination.width <= 0.0f || destination.height <= 0.0f)
        continue;

      const CanvasRenderContext renderContext = makeCanvasRenderContext(
          layer.view, destination, layer.viewport.pixelSnap);
      this->renderer2D->recordDisplayList(
          commandList, context.getDescriptorSets(), *this->resourceManager,
          layer.displayList,
          renderContext, out.width, out.height, this->frameSlot);
    }

    commandList.endRenderPass();
  }
};

}

bool DefaultRenderPipeline::create(RenderPipelineInit &) { return true; }

void DefaultRenderPipeline::destroy() {}

void DefaultRenderPipeline::renderFrame(RenderPipelineContext &context) {
  const RenderFramePacket &frame = context.frame;
  RenderGraph &graph = context.graph;

  const PixelRect outputRect{
      0.0f, 0.0f, static_cast<float>(context.outputWidth),
      static_cast<float>(context.outputHeight)};

  std::vector<PixelRect> viewPresentRects(frame.views.size());
  for (std::size_t i = 0; i < frame.views.size(); ++i) {
    viewPresentRects[i] =
        getPresentRect(frame.views[i].viewport, outputRect);
  }

  std::vector<PresentLayer> presentLayers;

  for (std::size_t i = 0; i < frame.views.size(); ++i) {
    const ViewPacket &view = frame.views[i];
    if (view.worldIndex < 0 ||
        static_cast<std::size_t>(view.worldIndex) >= frame.worlds.size())
      continue;

    const PixelRect &destination = viewPresentRects[i];
    const WorldPacket &world =
        frame.worlds[static_cast<std::size_t>(view.worldIndex)];

    for (std::size_t groupIndex = 0;
         groupIndex < view.groups.size(); ++groupIndex) {
      const RenderGroupPacket &group = view.groups[groupIndex];
      const ViewRaster raster =
          resolveViewRaster(view, group, &destination);
      if (raster.targetWidth <= 0 || raster.targetHeight <= 0)
        continue;

      ViewRenderer *renderer =
          context.viewRenderers.find(group.renderer);
      if (renderer == nullptr)
        renderer = context.viewRenderers.getDefault();
      if (renderer == nullptr) {
        std::fprintf(stderr, "RenderPipeline: 找不到可用 ViewRenderer\n");
        continue;
      }

      RenderViewContext viewContext{
          .graph = graph,
          .resourceManager = context.resourceManager,
          .renderer2D = context.renderer2D,
          .renderer3D = context.renderer3D,
          .fullscreenEffects = context.fullscreenEffects,
          .frame = frame,
          .view = view,
          .group = group,
          .world = world,
          .viewIndex = i,
          .groupIndex = groupIndex,
          .width = raster.targetWidth,
          .height = raster.targetHeight,
          .raster = raster,
          .colorFormat = RenderTargetFormat::RGBA8,
          .linearOutput =
              group.presentation.filter == ViewportConfig::Filter::LINEAR,
          .frameSerial = context.frameSerial,
          .frameSlot = context.frameSlot,
      };

      const RenderGraph::TextureHandle color =
          renderer->renderView(viewContext);
      if (!color)
        continue;

      presentLayers.push_back(PresentLayer{
          .color = color,
          .targetWidth = raster.targetWidth,
          .targetHeight = raster.targetHeight,
          .present = resolveViewPresent(view, raster, destination),
      });
    }
  }

  graph.addPass(
      "Output",
      std::make_unique<OutputRenderPass>(
          context.output, std::move(presentLayers),
          std::move(viewPresentRects), context.renderer2D,
          context.resourceManager, context.frameSlot, context.outputWidth,
          context.outputHeight));
}

}
