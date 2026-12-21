#include "engine/render/forward_pipeline.h"

#include "engine/render/blur_pass.h"
#include "engine/render/canvas_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/forward_pass.h"
#include "engine/render/glow_pass.h"
#include "engine/render/overlay_pass.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <utility>

namespace celeste::render {

ForwardPipeline::ForwardPipeline(Renderer2D &renderer2D, Renderer3D &renderer3D,
                                 std::string assetRoot,
                                 PostProcessConfig postProcess)
    : renderer2D(renderer2D), renderer3D(renderer3D),
      assetRoot(std::move(assetRoot)), postProcess(postProcess) {}

bool ForwardPipeline::create(rhi::RenderDevice &device,
                             const ViewportConfig &config) {
  this->clearPasses();

  const RenderTargetConfig sceneConfig{config.width, config.height,
                                       RenderTargetFormat::RGBA16F, true, true};
  const RenderTargetConfig canvasConfig{
      config.width, config.height, RenderTargetFormat::RGBA8, false, false};

  if (!this->target3D.create(device, sceneConfig) ||
      !this->target2D.create(device, canvasConfig))
    return false;

  this->addPass(
      std::make_unique<Forward3DPass>(this->renderer3D, this->target3D));

  if (this->postProcess.glowEnabled && this->postProcess.glowStrength > 0.0f) {
    const int blurWidth = std::max(1, config.width / 2);
    const int blurHeight = std::max(1, config.height / 2);
    const RenderTargetConfig blurConfig{
        blurWidth, blurHeight, RenderTargetFormat::RGBA16F, false, true};

    if (!this->blurA.create(device, blurConfig) ||
        !this->blurB.create(device, blurConfig))
      return false;

    auto blur =
        std::make_unique<BlurPass>(this->target3D, this->blurA, this->blurB);
    if (!blur->create(device, this->assetRoot))
      return false;
    this->addPass(std::move(blur));

    auto glow = std::make_unique<GlowPass>(this->blurB, this->target3D,
                                           this->postProcess.glowThreshold,
                                           this->postProcess.glowStrength);
    if (!glow->create(device, this->assetRoot))
      return false;
    this->addPass(std::move(glow));
  }

  this->addPass(
      std::make_unique<Canvas2DPass>(this->renderer2D, this->target2D));

  auto composite =
      std::make_unique<CompositePass>(&this->target3D, this->target2D);
  if (!composite->create(device, this->assetRoot))
    return false;
  this->addPass(std::move(composite));
  this->addPass(std::make_unique<OverlayPass>(this->renderer2D));
  return true;
}

void ForwardPipeline::execute(RenderContext &context) {
  this->executePasses(context);
}

} // namespace celeste::render
