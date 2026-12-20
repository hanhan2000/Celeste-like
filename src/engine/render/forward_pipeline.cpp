#include "engine/render/forward_pipeline.h"

#include "engine/render/canvas_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/forward_pass.h"
#include "engine/render/overlay_pass.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/device.h"

#include <utility>

namespace celeste::render {

ForwardPipeline::ForwardPipeline(Renderer2D &renderer2D,
                                 Renderer3D &renderer3D,
                                 std::string assetRoot)
    : renderer2D(renderer2D), renderer3D(renderer3D),
      assetRoot(std::move(assetRoot)) {}

bool ForwardPipeline::create(rhi::RenderDevice &device,
                             const ViewportConfig &config) {
  this->clearPasses();

  const RenderTargetConfig sceneConfig{
      config.width, config.height, RenderTargetFormat::RGBA16F, true, false};
  const RenderTargetConfig canvasConfig{
      config.width, config.height, RenderTargetFormat::RGBA8, false, false};

  if (!this->target3D.create(device, sceneConfig) ||
      !this->target2D.create(device, canvasConfig))
    return false;

  this->addPass(
      std::make_unique<Forward3DPass>(this->renderer3D, this->target3D));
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
