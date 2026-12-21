#include "engine/render/frame_renderer.h"

#include "engine/render/render_resource_manager.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cstddef>

namespace celeste::render {

bool FrameRenderer::create(rhi::RenderDevice &device,
                           const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  if (!this->renderer2D.create(device, assetRoot + "/shaders/component.vert",
                               assetRoot + "/shaders/component.frag",
                               assetRoot +
                                   "/shaders/component_silhouette.frag") ||
      !this->renderer3D.create(device, assetRoot) ||
      !this->compositePass.create(device, assetRoot) ||
      !this->blurPass.create(device, assetRoot) ||
      !this->screenDistortionPass.create(device, assetRoot) ||
      !this->layerCompositePass.create(device, assetRoot)) {
    this->destroy();
    return false;
  }

  return true;
}

void FrameRenderer::destroy() {
  this->layerCompositePass.destroy();
  this->screenDistortionPass.destroy();
  this->blurPass.destroy();
  this->compositePass.destroy();
  this->renderer3D.destroy();
  this->renderer2D.destroy();
  this->device = nullptr;
}

void FrameRenderer::renderFrame(const RenderFramePacket &frame,
                                rhi::CommandList &commandList,
                                const RenderTargetRef &output,
                                const RenderResourceManager &resources,
                                RenderTargetPool &targetPool,
                                std::uint64_t frameSerial,
                                std::uint32_t frameSlot) {
  RenderGraph &graph = this->graph;
  graph.beginFrame(*this->device, targetPool, frameSerial);

  const RenderGraph::TextureHandle outputHandle =
      graph.importTexture(output, RenderGraph::TextureDesc{
                                      .width = output.width,
                                      .height = output.height,
                                      .format = RenderTargetFormat::RGBA8,
                                      .color = true,
                                      .depth = false,
                                      .depthSampled = false,
                                      .linear = false,
                                  });

  struct ViewResult {
    RenderGraph::TextureHandle color;
  };

  std::vector<ViewResult> viewResults(frame.views.size());
  std::vector<Renderer3D::FrameData> frame3D(frame.views.size());
  std::vector<bool> frame3DPrepared(frame.views.size(), false);

  const PixelRect outputRect{0.0f, 0.0f, static_cast<float>(output.width),
                             static_cast<float>(output.height)};

  for (std::size_t i = 0; i < frame.views.size(); ++i) {
    const ViewPacket &view = frame.views[i];
    if (view.worldIndex < 0 ||
        static_cast<std::size_t>(view.worldIndex) >= frame.worlds.size())
      continue;

    int renderPixelScale = 1;
    const PixelRect viewDestination =
        getPresentRect(view.viewport, outputRect);
    if (view.viewport.pixelSnap && view.viewport.width > 0 &&
        view.viewport.height > 0 && viewDestination.width > 0.0f &&
        viewDestination.height > 0.0f) {
      const float scaleX =
          viewDestination.width / static_cast<float>(view.viewport.width);
      const float scaleY =
          viewDestination.height / static_cast<float>(view.viewport.height);
      const int roundedX = static_cast<int>(std::lround(scaleX));
      const int roundedY = static_cast<int>(std::lround(scaleY));
      if (roundedX >= 1 && roundedX == roundedY &&
          std::fabs(scaleX - static_cast<float>(roundedX)) < 0.01f &&
          std::fabs(scaleY - static_cast<float>(roundedY)) < 0.01f)
        renderPixelScale = roundedX;
    }

    const int width = view.viewport.width * renderPixelScale;
    const int height = view.viewport.height * renderPixelScale;
    if (width <= 0 || height <= 0)
      continue;

    const WorldPacket &world =
        frame.worlds[static_cast<std::size_t>(view.worldIndex)];

    const bool linearOutput =
        view.viewport.filter == ViewportConfig::Filter::LINEAR;

    RenderGraph::TextureHandle composed = graph.createTexture(
        RenderGraph::TextureDesc{
            .width = width,
            .height = height,
            .format = RenderTargetFormat::RGBA8,
            .color = true,
            .depth = false,
            .depthSampled = false,
            .linear = linearOutput,
        });

    auto backgroundPass = graph.addPass("ViewBackground");
    backgroundPass.write(composed, rhi::ResourceState::RenderTarget);
    backgroundPass.execute([&, i, composed](RenderPassContext &ctx) {
      const ViewPacket &viewPacket = ctx.getFramePacket().views[i];
      const RenderTargetRef &target = ctx.getTarget(composed);
      rhi::CommandList &cmd = ctx.getCommandList();
      rhi::ClearDesc clear;
      clear.color = true;
      clear.r = viewPacket.background.x;
      clear.g = viewPacket.background.y;
      clear.b = viewPacket.background.z;
      clear.a = 1.0f;
      cmd.beginRenderTarget(target.handle, clear);
      cmd.endRenderTarget();
    });

    for (std::size_t layerIndex = 0; layerIndex < view.layers.size();
         ++layerIndex) {
      const ViewLayerPacket &layer = view.layers[layerIndex];
      RenderGraph::TextureHandle layerTarget;

      if (layer.scene3D) {
        if (!frame3DPrepared[i]) {
          this->renderer3D.prepareFrame(view, world, resources, frameSlot,
                                        frame3D[i]);
          frame3DPrepared[i] = true;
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
        if (frame3D[i].shadowEnabled) {
          shadowMap = graph.createTexture(RenderGraph::TextureDesc{
              .width = 2048,
              .height = 2048,
              .format = RenderTargetFormat::Depth24,
              .color = false,
              .depth = true,
              .depthSampled = true,
              .linear = false,
          });

          auto shadow = graph.addPass("Shadow3D");
          shadow.write(shadowMap, rhi::ResourceState::DepthWrite);
          shadow.execute([&, i, shadowMap](RenderPassContext &ctx) {
            this->renderer3D.recordShadowPass(ctx.getCommandList(), frame3D[i],
                                              ctx.getTarget(shadowMap));
          });
        }

        auto forward3D = graph.addPass("Forward3D");
        forward3D.write(scene3D, rhi::ResourceState::RenderTarget);
        if (shadowMap)
          forward3D.read(shadowMap, rhi::ResourceState::ShaderRead);
        forward3D.execute([&, i, scene3D, shadowMap](RenderPassContext &ctx) {
          const RenderTargetRef *shadow =
              shadowMap ? &ctx.getTarget(shadowMap) : nullptr;
          this->renderer3D.recordForwardPass(ctx.getCommandList(), frame3D[i],
                                             ctx.getTarget(scene3D), shadow,
                                             resources);
        });

        RenderGraph::TextureHandle blurB;
        if (layer.postProcess.glowEnabled &&
            layer.postProcess.glowStrength > 0.0f) {
          const int blurWidth = std::max(1, width / 2);
          const int blurHeight = std::max(1, height / 2);
          const RenderGraph::TextureHandle blurA = graph.createTexture(
              RenderGraph::TextureDesc{
                  .width = blurWidth,
                  .height = blurHeight,
                  .format = RenderTargetFormat::RGBA16F,
                  .color = true,
                  .depth = false,
                  .depthSampled = false,
                  .linear = true,
              });
          blurB = graph.createTexture(RenderGraph::TextureDesc{
              .width = blurWidth,
              .height = blurHeight,
              .format = RenderTargetFormat::RGBA16F,
              .color = true,
              .depth = false,
              .depthSampled = false,
              .linear = true,
          });

          auto blurH = graph.addPass("BlurH");
          blurH.read(scene3D, rhi::ResourceState::ShaderRead);
          blurH.write(blurA, rhi::ResourceState::RenderTarget);
          blurH.execute([&, scene3D, blurA](RenderPassContext &ctx) {
            this->blurPass.record(ctx.getCommandList(), ctx.getTarget(scene3D),
                                  ctx.getTarget(blurA), true);
          });

          auto blurV = graph.addPass("BlurV");
          blurV.read(blurA, rhi::ResourceState::ShaderRead);
          blurV.write(blurB, rhi::ResourceState::RenderTarget);
          blurV.execute([&, blurA, blurB](RenderPassContext &ctx) {
            this->blurPass.record(ctx.getCommandList(), ctx.getTarget(blurA),
                                  ctx.getTarget(blurB), false);
          });
        }

        layerTarget = graph.createTexture(RenderGraph::TextureDesc{
            .width = width,
            .height = height,
            .format = RenderTargetFormat::RGBA8,
            .color = true,
            .depth = false,
            .depthSampled = false,
            .linear = linearOutput,
        });

        auto composite3D = graph.addPass("Scene3DComposite");
        composite3D.write(layerTarget, rhi::ResourceState::RenderTarget);
        composite3D.read(scene3D, rhi::ResourceState::ShaderRead);
        if (blurB)
          composite3D.read(blurB, rhi::ResourceState::ShaderRead);
        composite3D.execute([&, i, layerIndex, scene3D, blurB,
                             layerTarget](RenderPassContext &ctx) {
          const ViewPacket &viewPacket = ctx.getFramePacket().views[i];
          const ViewLayerPacket &layerPacket =
              viewPacket.layers[layerIndex];
          const RenderTargetRef *glow =
              blurB ? &ctx.getTarget(blurB) : nullptr;
          this->compositePass.record(
              ctx.getCommandList(), ctx.getTarget(layerTarget),
              &ctx.getTarget(scene3D), nullptr, glow, viewPacket.background,
              layerPacket.postProcess);
        });
      } else {
        if (layer.canvas.empty())
          continue;

        layerTarget = graph.createTexture(RenderGraph::TextureDesc{
            .width = width,
            .height = height,
            .format = RenderTargetFormat::RGBA8,
            .color = true,
            .depth = false,
            .depthSampled = false,
            .linear = linearOutput,
        });

        auto layer2DPass = graph.addPass("Layer2D");
        layer2DPass.write(layerTarget, rhi::ResourceState::RenderTarget);
        layer2DPass.execute([&, i, layerIndex,
                             layerTarget](RenderPassContext &ctx) {
          const ViewPacket &viewPacket = ctx.getFramePacket().views[i];
          const ViewLayerPacket &layerPacket =
              viewPacket.layers[layerIndex];
          const RenderTargetRef &target = ctx.getTarget(layerTarget);
          rhi::CommandList &cmd = ctx.getCommandList();

          rhi::ClearDesc clear;
          clear.color = true;
          clear.r = 0.0f;
          clear.g = 0.0f;
          clear.b = 0.0f;
          clear.a = 0.0f;
          cmd.beginRenderTarget(target.handle, clear);

          const PixelRect targetRect{0.0f, 0.0f,
                                     static_cast<float>(target.width),
                                     static_cast<float>(target.height)};
          const CanvasRenderContext renderContext = makeCanvasRenderContext(
              viewPacket.view2D, targetRect, viewPacket.viewport.pixelSnap,
              static_cast<float>(target.width) /
                  std::max(viewPacket.view2D.size.getX(), 1.0f));
          this->renderer2D.recordDisplayList(
              cmd, resources, layerPacket.canvas, renderContext, target.width,
              target.height, frameSlot);
          cmd.endRenderTarget();
        });
      }

      if (!layer.postProcess.distortionBursts.empty()) {
        const RenderGraph::TextureHandle displacement = graph.createTexture(
            RenderGraph::TextureDesc{
                .width = width,
                .height = height,
                .format = RenderTargetFormat::RGBA8,
                .color = true,
                .depth = false,
                .depthSampled = false,
                .linear = false,
            });

        auto displacementPass = graph.addPass("DisplacementMap");
        displacementPass.write(displacement,
                               rhi::ResourceState::RenderTarget);
        displacementPass.execute([&, i, layerIndex,
                                  displacement](RenderPassContext &ctx) {
          const ViewPacket &viewPacket = ctx.getFramePacket().views[i];
          const ViewLayerPacket &layerPacket =
              viewPacket.layers[layerIndex];
          this->screenDistortionPass.recordDisplacement(
              ctx.getCommandList(), ctx.getTarget(displacement),
              viewPacket.view2D, viewPacket.viewport.pixelSnap,
              layerPacket.postProcess.distortionBursts);
        });

        const RenderGraph::TextureHandle distorted = graph.createTexture(
            RenderGraph::TextureDesc{
                .width = width,
                .height = height,
                .format = RenderTargetFormat::RGBA8,
                .color = true,
                .depth = false,
                .depthSampled = false,
                .linear = linearOutput,
            });

        auto distort = graph.addPass("ScreenDistortion");
        distort.read(layerTarget, rhi::ResourceState::ShaderRead);
        distort.read(displacement, rhi::ResourceState::ShaderRead);
        distort.write(distorted, rhi::ResourceState::RenderTarget);
        distort.execute([&, layerTarget, displacement,
                         distorted](RenderPassContext &ctx) {
          this->screenDistortionPass.recordDistort(
              ctx.getCommandList(), ctx.getTarget(layerTarget),
              ctx.getTarget(displacement), ctx.getTarget(distorted));
        });
        layerTarget = distorted;
      }

      const RenderGraph::TextureHandle next = graph.createTexture(
          RenderGraph::TextureDesc{
              .width = width,
              .height = height,
              .format = RenderTargetFormat::RGBA8,
              .color = true,
              .depth = false,
              .depthSampled = false,
              .linear = linearOutput,
          });

      auto layerComposite = graph.addPass("LayerComposite");
      layerComposite.read(composed, rhi::ResourceState::ShaderRead);
      layerComposite.read(layerTarget, rhi::ResourceState::ShaderRead);
      layerComposite.write(next, rhi::ResourceState::RenderTarget);
      layerComposite.execute([&, composed, layerTarget,
                              next](RenderPassContext &ctx) {
        this->layerCompositePass.record(
            ctx.getCommandList(), ctx.getTarget(composed),
            ctx.getTarget(layerTarget), ctx.getTarget(next));
      });
      composed = next;
    }

    viewResults[i].color = composed;
  }

  auto outputPass = graph.addPass("Output");
  outputPass.write(outputHandle, rhi::ResourceState::RenderTarget);
  for (const ViewResult &result : viewResults) {
    if (result.color)
      outputPass.read(result.color, rhi::ResourceState::ShaderRead);
  }

  outputPass.execute([&, outputHandle](RenderPassContext &ctx) {
    const RenderFramePacket &framePacket = ctx.getFramePacket();
    rhi::CommandList &cmd = ctx.getCommandList();
    const RenderTargetRef &out = ctx.getTarget(outputHandle);

    if (!out.handle || out.width <= 0 || out.height <= 0)
      return;

    rhi::ClearDesc clear;
    clear.color = true;
    clear.r = framePacket.clearColor.x;
    clear.g = framePacket.clearColor.y;
    clear.b = framePacket.clearColor.z;
    clear.a = 1.0f;
    cmd.beginRenderTarget(out.handle, clear);

    const PixelRect outputRect{0.0f, 0.0f, static_cast<float>(out.width),
                               static_cast<float>(out.height)};

    std::vector<PixelRect> viewRects(framePacket.views.size());
    for (std::size_t i = 0; i < framePacket.views.size(); ++i)
      viewRects[i] = getPresentRect(framePacket.views[i].viewport, outputRect);

    for (std::size_t i = 0; i < framePacket.views.size(); ++i) {
      if (!viewResults[i].color)
        continue;

      const RenderTargetRef &source = ctx.getTarget(viewResults[i].color);
      const PixelRect &destination = viewRects[i];
      if (destination.width <= 0.0f || destination.height <= 0.0f)
        continue;

      const ViewPacket &view = framePacket.views[i];
      float sourceX = 0.0f;
      float sourceY = 0.0f;
      float sourceWidth = static_cast<float>(source.width);
      float sourceHeight = static_cast<float>(source.height);

      const float zoom = view.zoom.scale;
      const View2D renderView =
          snapView2D(view.view2D, view.viewport.pixelSnap);
      if (zoom > 1.0f && renderView.size.getX() > 0.0f &&
          renderView.size.getY() > 0.0f) {
        const float focusX = view.zoom.focus.getX() / renderView.size.getX() *
                             static_cast<float>(source.width);
        const float focusY = view.zoom.focus.getY() / renderView.size.getY() *
                             static_cast<float>(source.height);

        sourceWidth = static_cast<float>(source.width) / zoom;
        sourceHeight = static_cast<float>(source.height) / zoom;

        const float targetZoom = view.zoom.targetScale;
        if (targetZoom > 1.0f) {
          const float originScaleX =
              (targetZoom * focusX - static_cast<float>(source.width) * 0.5f) /
              (targetZoom - 1.0f);
          const float originScaleY =
              (targetZoom * focusY - static_cast<float>(source.height) * 0.5f) /
              (targetZoom - 1.0f);
          sourceX = originScaleX * (zoom - 1.0f) / zoom;
          sourceY = originScaleY * (zoom - 1.0f) / zoom;
        }

        sourceX = std::clamp(sourceX, 0.0f,
                             static_cast<float>(source.width) - sourceWidth);
        sourceY = std::clamp(sourceY, 0.0f,
                             static_cast<float>(source.height) - sourceHeight);
      }

      const float u0 = sourceX / static_cast<float>(source.width);
      const float u1 =
          (sourceX + sourceWidth) / static_cast<float>(source.width);
      const float v0 = 1.0f - sourceY / static_cast<float>(source.height);
      const float v1 =
          1.0f - (sourceY + sourceHeight) / static_cast<float>(source.height);

      this->renderer2D.recordTargetRegion(cmd, source, destination, u0, v0, u1,
                                          v1, out.width, out.height, frameSlot);
    }

    for (const CanvasLayerPacket &layer : framePacket.layers) {
      if (!layer.visible || layer.displayList.empty())
        continue;

      const PixelRect *layout = nullptr;
      if (layer.layoutView >= 0 &&
          static_cast<std::size_t>(layer.layoutView) < viewRects.size())
        layout = &viewRects[static_cast<std::size_t>(layer.layoutView)];

      const PixelRect destination =
          layout != nullptr ? getPresentRect(layer.viewport, *layout)
                            : getPresentRect(layer.viewport, outputRect);
      if (destination.width <= 0.0f || destination.height <= 0.0f)
        continue;

      const CanvasRenderContext renderContext = makeCanvasRenderContext(
          layer.view, destination, layer.viewport.pixelSnap);
      this->renderer2D.recordDisplayList(cmd, resources, layer.displayList,
                                         renderContext, out.width, out.height,
                                         frameSlot);
    }

    cmd.endRenderTarget();
  });

  graph.compile();
  graph.execute(commandList, frame);
  graph.endFrame();
}

} // namespace celeste::render
