#include "engine/render/canvas_pipeline.h"

#include "engine/render/canvas_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/overlay_pass.h"
#include "engine/render/renderer2d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/device.h"

#include <utility>

namespace celeste::render {

Canvas2DPipeline::Canvas2DPipeline(Renderer2D &renderer2D,
                                   std::string assetRoot)
    : renderer2D(renderer2D), assetRoot(std::move(assetRoot)) {}

bool Canvas2DPipeline::create(rhi::RenderDevice &device,
                              const ViewportConfig &config) {
  this->clearPasses();

  const RenderTargetConfig targetConfig{
      config.width, config.height, RenderTargetFormat::RGBA8, false, false};
  if (!this->target2D.create(device, targetConfig))
    return false;

  this->addPass(
      std::make_unique<Canvas2DPass>(this->renderer2D, this->target2D));

  auto composite = std::make_unique<CompositePass>(nullptr, this->target2D);
  if (!composite->create(device, this->assetRoot))
    return false;
  this->addPass(std::move(composite));
  this->addPass(std::make_unique<OverlayPass>(this->renderer2D));
  return true;
}

void Canvas2DPipeline::execute(RenderContext &context) {
  this->executePasses(context);
}

} // namespace celeste::render
